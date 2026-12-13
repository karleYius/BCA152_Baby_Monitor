#include "AppMem.hpp"
#include <cinttypes>
#include "sdkconfig.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#if CONFIG_SPIRAM
#include "esp_psram.h"
#endif

namespace app {
namespace {
constexpr char tag[] = "monitor";

void log_heap(const char *name, uint32_t caps)
{
    multi_heap_info_t heap{};
    heap_caps_get_info(&heap, caps);
    ESP_LOGI(tag, "%s bytes: total=%zu free=%zu minimum=%zu largest=%zu",
             name, heap_caps_get_total_size(caps), heap.total_free_bytes,
             heap.minimum_free_bytes, heap.largest_free_block);
}
}

void AppMem::hardware() const
{
    esp_chip_info_t chip{};
    esp_chip_info(&chip);
    ESP_LOGI(tag, "IDF %s, chip=%s (model %d), revision=%u.%02u, cores=%u",
             esp_get_idf_version(), chip.model == CHIP_ESP32S3 ? "ESP32-S3" : "unknown",
             static_cast<int>(chip.model), chip.revision / 100, chip.revision % 100, chip.cores);

    uint32_t bytes = 0;
    const auto result = esp_flash_get_physical_size(nullptr, &bytes);
    ESP_LOGI(tag, "Configured flash: %s", CONFIG_ESPTOOLPY_FLASHSIZE);
    if (result == ESP_OK) {
        ESP_LOGI(tag, "Physical flash: %" PRIu32 " bytes", bytes);
    } else {
        ESP_LOGE(tag, "Physical flash query failed: %s", esp_err_to_name(result));
    }

#if CONFIG_SPIRAM
    if (esp_psram_is_initialized()) {
        ESP_LOGI(tag, "PSRAM initialized: %zu bytes", esp_psram_get_size());
    } else {
        ESP_LOGW(tag, "PSRAM initialization unavailable, check module and mode");
    }
#else
    ESP_LOGI(tag, "PSRAM disabled in build, physical presence unknown");
#endif
}

void AppMem::print() const
{
    log_heap("Internal", MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
#if CONFIG_SPIRAM
    if (esp_psram_is_initialized()) {
        log_heap("External", MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    }
#endif
    ESP_LOGI(tag, "Main task minimum unused stack: %u bytes",
             static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
}

void AppMem::periodic_timer_callback(void* arg)
{
    // Keep logging and the stack watermark measurement on the main task.
    auto& self = *static_cast<AppMem*>(arg);
    xTaskNotify(self.m_owner, sampleDue, eSetBits);
}

bool AppMem::monitor()
{
    m_owner = xTaskGetCurrentTaskHandle();
    esp_timer_create_args_t args{};
    args.callback = periodic_timer_callback;
    args.arg = this;
    args.name = "app-mem";
    auto err = esp_timer_create(&args, &m_periodic_timer);
    if (err == ESP_OK) {
        err = esp_timer_start_periodic(m_periodic_timer, 10'000'000);
        if (err == ESP_OK) return true;
        esp_timer_delete(m_periodic_timer);
        m_periodic_timer = nullptr;
    }
    ESP_LOGW(tag, "Periodic timer unavailable: %s", esp_err_to_name(err));
    return false;
}
} // namespace app
