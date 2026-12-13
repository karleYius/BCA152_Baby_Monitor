#pragma once
#include "AudioSamples.hpp"
#include "AppEvents.hpp"
#include "driver/i2s_std.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

namespace app {
class AppAudio {
public:
    using CryCallback = void (*)(bool);
    explicit AppAudio(AppEvents& events) : m_events(events) {}
    bool init(CryCallback callback);
    bool start();

private:
    static constexpr size_t block = 160;
    static_assert(audio::rate % block == 0);
    AppEvents& m_events;
    CryCallback m_crying_fn{};
    i2s_chan_handle_t rx{};
    QueueHandle_t available{}, ready{};
    audio::Frame* pool[2]{};
    int32_t words[block * 2]{};
    volatile uint32_t overruns{};
    bool configure();
    void cleanup();
    static bool overflow(i2s_chan_handle_t, i2s_event_data_t*, void*);
    static void feedTask(void* arg);
    static void actionTask(void* arg);
    void capture();
    void infer();
    audio::Frame* receive();
    void release(audio::Frame* frame);
};
}
