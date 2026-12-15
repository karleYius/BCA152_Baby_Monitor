#include "AppAudio.hpp"
#include "AppML.hpp"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_log.h"
#include <cmath>
#include <algorithm>

namespace app {
using audio::Frame;
static_assert(audio::rate == AppML::samples);

bool IRAM_ATTR AppAudio::overflow(i2s_chan_handle_t, i2s_event_data_t*, void* arg) {
    auto& self = *static_cast<AppAudio*>(arg);
    __atomic_fetch_add(&self.overruns, 1, __ATOMIC_RELAXED);
    return false;
}

void AppAudio::feedTask(void* arg) {
    // Wait until both tasks exist before entering the driver.
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    static_cast<AppAudio*>(arg)->capture();
}

void AppAudio::actionTask(void* arg) {
    static_cast<AppAudio*>(arg)->infer();
}

void AppAudio::infer() {
    uint32_t previous = 0;
    for (;;) {
        auto f = receive();
        if (!f) {
            m_events.observe(-1);
            continue;
        }
        if (previous && f->sequence != previous+1) m_events.observe(-1);
        previous = f->sequence;
        const auto start = esp_timer_get_time();
        if (start - f->completed >= 1000000 || !audio::usable(f->pcm, audio::rate)) {
            release(f);
            m_events.observe(-1);
            ESP_LOGW("ml", "Stale, constant or pure-tone input; no classification");
            continue;
        }
        float noise;
        const auto inferenceStart = esp_timer_get_time();
        const float score = AppML::classify(f->pcm, audio::rate, &noise);
        const auto end = esp_timer_get_time();
        const double inferenceMs = (end - inferenceStart) / 1000.0;
        release(f);
        if (score < 0 || end - start >= 3000000) {
            m_events.observe(-1);
            ESP_LOGW("ml", "Classification unavailable | inference=%.2f ms", inferenceMs);
            continue;
        }
        auto transition = m_events.observe(score);
        if (transition) m_crying_fn(*transition);
        const bool confirmed = m_events.snapshot().crying;
        ESP_LOGI("ml", "crying=%.2f%% | noise=%.2f%% | inference=%.2f ms | crying confirmed=%s | stack=%u",
                 score * 100.0, noise * 100.0, inferenceMs, confirmed ? "YES" : "NO",
                 (unsigned)uxTaskGetStackHighWaterMark(nullptr));
    }
}

void AppAudio::capture() {
    uint32_t sequence = 0, drops = 0;
    for (;;) {
        Frame* frame = nullptr;
        xQueueReceive(available, &frame, 0);
        const auto before = __atomic_load_n(&overruns, __ATOMIC_RELAXED);
        size_t used = 0;
        int peak = 0;
        uint64_t energy = 0;
        while (used < audio::rate) {
            size_t bytes = 0;
            auto err = i2s_channel_read(rx, words, sizeof words, &bytes, 200);
            if (err != ESP_OK || bytes != sizeof words ||
                before != __atomic_load_n(&overruns, __ATOMIC_RELAXED)) {
                ESP_LOGW("audio", "Discarding discontinuous window: %s, %zu bytes", esp_err_to_name(err), bytes);
                vTaskDelay(pdMS_TO_TICKS(50));
                break;
            }
            if (!frame) break; // drain one DMA block, then retry without blocking
            if (!audio::unpack(words, block, frame->pcm+used, audio::rate-used)) break;
            for (size_t i=used; i<used+block; ++i) {
                const int value = frame->pcm[i];
                peak = std::max(peak, std::abs(value));
                energy += value*value;
            }
            used += block;
        }
        ++sequence;
        if (used != audio::rate) {
            ++drops;
            if (frame) release(frame);
            continue;
        }
        frame->completed = esp_timer_get_time();
        frame->sequence = sequence;
        if (xQueueSend(ready, &frame, 0) != pdTRUE) {
            ++drops;
            release(frame);
        }
        if (sequence % 10 == 1 || peak == 0)
            ESP_LOGI("audio", "peak=%d RMS=%.1f discarded=%lu stack=%u", peak,
                     sqrt(double(energy)/audio::rate), (unsigned long)drops,
                     (unsigned)uxTaskGetStackHighWaterMark(nullptr));
    }
}

bool AppAudio::configure() {
    i2s_chan_config_t channel = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);
    channel.dma_frame_num = block;
    channel.dma_desc_num = 6;
    if (i2s_new_channel(&channel, nullptr, &rx) != ESP_OK) return false;
    i2s_std_config_t cfg{};
    cfg.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(audio::rate);
    cfg.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO);
    cfg.gpio_cfg.mclk = I2S_GPIO_UNUSED;
    cfg.gpio_cfg.bclk = gpio_num_t(audio::bclk);
    cfg.gpio_cfg.ws = gpio_num_t(audio::ws);
    cfg.gpio_cfg.dout = I2S_GPIO_UNUSED;
    cfg.gpio_cfg.din = gpio_num_t(audio::data);
    i2s_event_callbacks_t cb{};
    cb.on_recv_q_ovf = overflow;
    return i2s_channel_init_std_mode(rx, &cfg) == ESP_OK &&
           i2s_channel_register_event_callback(rx, &cb, this) == ESP_OK;
}

bool AppAudio::init(CryCallback callback) {
    if (!callback || available) return false;
    m_crying_fn = callback;
    available = xQueueCreate(2, sizeof(Frame*));
    ready = xQueueCreate(1, sizeof(Frame*));
    if (available && ready) {
        for (auto& f : pool) {
            f = static_cast<Frame*>(heap_caps_malloc(sizeof(Frame), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
            if (!f) f = static_cast<Frame*>(heap_caps_malloc(sizeof(Frame), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
            if (f) release(f);
        }
        if (pool[0] && pool[1] && configure()) return true;
    }
    cleanup();
    return false;
}

bool AppAudio::start() {
    TaskHandle_t feed = nullptr;
    if (!rx) return false;
    if (i2s_channel_enable(rx) == ESP_OK &&
        xTaskCreate(feedTask, "feed", 4096, this, 6, &feed) == pdPASS) {
        if (xTaskCreatePinnedToCore(actionTask, "action", 12288, this, 4, nullptr, 1) == pdPASS) {
            xTaskNotifyGive(feed);
            return true;
        }
        vTaskDelete(feed);
    }
    cleanup();
    return false;
}

void AppAudio::cleanup() {
    if (rx) {
        i2s_channel_disable(rx);
        i2s_del_channel(rx);
        rx = nullptr;
    }
    for (auto& f : pool) {
        heap_caps_free(f);
        f = nullptr;
    }
    if (available) vQueueDelete(available);
    if (ready) vQueueDelete(ready);
    available = ready = nullptr;
    ESP_LOGE("audio", "Capture unavailable. Check heap, I2S and task allocation");
}

Frame* AppAudio::receive() {
    Frame* f = nullptr;
    xQueueReceive(ready, &f, pdMS_TO_TICKS(2000));
    return f;
}
void AppAudio::release(Frame* frame) {
    if (!frame || xQueueSend(available, &frame, 0) != pdTRUE)
        ESP_LOGE("audio", "Buffer ownership error");
}
}
