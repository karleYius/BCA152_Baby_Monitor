// Host-only fault injection for the real AppAudio.cpp initialization and capture loop.
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <cstring>
#include "../main/AudioSamples.hpp"

static int fail, queues, buffers, channels, reads, requested;
static void (*runCapture)(void*);
static void (*runAction)(void*);
static void* taskArg;
static bool notified;
static int classifications, transitions;
struct Stop {};
struct Queue { size_t capacity; std::deque<app::audio::Frame*> items; };
using QueueHandle_t = Queue*;
static Queue* xQueueCreate(size_t capacity, size_t bytes) {
    assert(bytes == sizeof(app::audio::Frame*));
    if (++requested == fail) return nullptr;
    ++queues;
    return new Queue{capacity,{}};
}
static int xQueueReceive(Queue* q, app::audio::Frame** f, int timeout) {
    if (q->items.empty() && timeout) throw Stop{};
    if (q->items.empty()) return 0;
    *f=q->items.front();
    q->items.pop_front();
    return 1;
}
static int xQueueSend(Queue* q, app::audio::Frame** f, int) {
    if (q->items.size()==q->capacity) return 0;
    q->items.push_back(*f);
    if (q->capacity == 1) {
        assert(q->items.size()==1);
        assert((*f)->sequence==uint32_t(classifications+2) && (*f)->completed==1234567);
        assert((*f)->pcm[0]==0 && (*f)->pcm[15999]==99);
        // Simulate the consumer running until the queue becomes empty.
        try { runAction(taskArg); } catch (const Stop&) {}
        assert(q->items.empty());
    }
    return 1;
}
static void vQueueDelete(Queue* q) { --queues; delete q; }
constexpr int MALLOC_CAP_SPIRAM=1, MALLOC_CAP_INTERNAL=2, MALLOC_CAP_8BIT=4;
static void* heap_caps_malloc(size_t n, int flags) {
    if (flags & MALLOC_CAP_SPIRAM) return nullptr;
    if (++requested == fail) return nullptr;
    ++buffers;
    return malloc(n);
}
static void heap_caps_free(void* f) { if(f) --buffers; free(f); }

#define IRAM_ATTR
#define I2S_CHANNEL_DEFAULT_CONFIG(a,b) {}
#define I2S_STD_CLK_DEFAULT_CONFIG(rate) rate
#define I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(width,mode) 32
#define ESP_LOGE(...) ((void)0)
#define ESP_LOGW(...) ((void)0)
static unsigned uxTaskGetStackHighWaterMark(void*) { return 2048; }
static int logged;
template<class... Args>
static void checkLog(const char* tag, const char* format, Args... args) {
    if (strcmp(tag,"ml")) return;
    char line[160];
    std::snprintf(line,sizeof line,format,args...);
    ++logged;
    assert(strstr(line,logged<=2 ? "crying=92.00% | noise=8.00%" : "crying=10.00% | noise=90.00%"));
    assert(strstr(line,"inference=12.34 ms"));
    assert(strstr(line,logged>=2 && logged<=4 ? "crying confirmed=YES" : "crying confirmed=NO"));
}
#define ESP_LOGI checkLog
constexpr int ESP_OK=0, I2S_GPIO_UNUSED=-1, pdTRUE=1, pdPASS=1;
using gpio_num_t=int;
using i2s_chan_handle_t=void*;
struct i2s_event_data_t {};
struct i2s_event_callbacks_t { bool (*on_recv_q_ovf)(void*,i2s_event_data_t*,void*); };
struct i2s_chan_config_t {size_t dma_frame_num, dma_desc_num;};
struct i2s_std_config_t {
    int clk_cfg, slot_cfg;
    struct {int mclk,bclk,ws,dout,din;} gpio_cfg;
};
static int i2s_new_channel(i2s_chan_config_t*,void*,void** rx) {
    if (fail==5) return -1;
    *rx=&channels;
    ++channels;
    return 0;
}
static int i2s_channel_init_std_mode(void*,i2s_std_config_t* cfg) {
    assert(cfg->clk_cfg==16000 && cfg->gpio_cfg.din==app::audio::data);
    return fail==6;
}
static int i2s_channel_register_event_callback(void*,i2s_event_callbacks_t*,void*) {return fail==7;}
static int i2s_channel_enable(void*) {return fail==8;}
static void i2s_channel_disable(void*) {}
static void i2s_del_channel(void*) {--channels;}
static int pdMS_TO_TICKS(int n) {return n;}
static void vTaskDelay(int) {}
static bool inferenceDone;
static int64_t esp_timer_get_time() {
    if (!inferenceDone) return 1234567;
    inferenceDone=false;
    return 1234567+12340;
}
using TaskHandle_t=void*;
constexpr int portMAX_DELAY=-1;
static int xTaskCreate(void (*fn)(void*),const char*,int,void* arg,int,void** task) {
    runCapture=fn;
    taskArg=arg;
    *task=arg;
    return fail!=9;
}
static int xTaskCreatePinnedToCore(void (*fn)(void*),const char*,int,void* arg,int,void*,int) {
    assert(arg==taskArg);
    runAction=fn;
    return fail!=10;
}
static void xTaskNotifyGive(void* task) { assert(task==taskArg); notified=true; }
static void ulTaskNotifyTake(int,int) { assert(notified); }
static void vTaskDelete(void*) { runCapture=nullptr; }
static int i2s_channel_read(void*,int32_t* dst,size_t bytes,size_t* got,int) {
    if (++reads==502) throw Stop{};
    for (size_t i=0;i<bytes/sizeof(int32_t);i+=2) {
        dst[i]=((reads-2)%100)*65536;
        dst[i+1]=INT32_MAX;
    }
    *got=reads==1?bytes/2:bytes;
    return ESP_OK;
}
constexpr int NVS_READWRITE=1, ESP_ERR_NVS_NOT_FOUND=2;
static int nvs_open(const char*,int,uint32_t* h) { *h=1; return ESP_OK; }
static int readResult=ESP_OK, closes=0;
static void nvs_close(uint32_t h) { assert(h==1); ++closes; }
static int nvs_get_u32(uint32_t,const char*,uint32_t* n) {
    if (readResult==ESP_OK) *n=5;
    return readResult;
}
static int nvs_set_u32(uint32_t,const char*,uint32_t n) { assert(n==6); return ESP_OK; }
static int nvs_commit(uint32_t) { return ESP_OK; }
static const char* esp_err_to_name(int) { return "error"; }
#include "../main/AppEvents.cpp"
#include "../main/AppAudio.cpp"

float app::AppML::classify(const int16_t*,size_t n,float* noise) {
    assert(n==samples);
    inferenceDone=true;
    *noise=classifications<2 ? .08f : .90f;
    return ++classifications<=2 ? .92f : .1f;
}

#ifndef BABY_MONITOR_UNITY
int main(int argc,char** argv) {
    assert(argc==2);
    fail=atoi(argv[1]);
    readResult=-1;
    app::AppEvents unreadable;
    unreadable.init();
    assert(closes==1 && unreadable.snapshot().total==0);
    readResult=ESP_ERR_NVS_NOT_FOUND;
    app::AppEvents empty;
    empty.init();
    assert(closes==1 && empty.snapshot().total==0);
    readResult=ESP_OK;
    app::AppEvents events;
    events.init();
    app::AppAudio audio(events);
    bool started=audio.init([](bool crying) {
        assert(crying==(transitions==0));
        ++transitions;
    }) && audio.start();
    if (fail) {
        assert(!started && !notified);
        if (fail==10) assert(!runCapture);
        assert(!channels && !queues && !buffers);
        return 0;
    }
    assert(started && runCapture && runAction);
    try {runCapture(taskArg);} catch (const Stop&) {}
    assert(classifications==5 && logged==5 && transitions==2);
    assert(events.snapshot().session==1 && events.snapshot().total==6);
    const auto finalState = events.snapshot();
    assert(finalState.valid && !finalState.crying && finalState.session == 1);
    assert(finalState.alerts == 1);
    events.persist();
}
#endif
