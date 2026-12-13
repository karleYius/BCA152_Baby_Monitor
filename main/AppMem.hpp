#pragma once
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace app {
class AppMem {
public:
    void hardware() const;
    void print() const;
    bool monitor();
    static constexpr uint32_t sampleDue = 1u << 0;

private:
    static void periodic_timer_callback(void* arg);
    esp_timer_handle_t m_periodic_timer{};
    TaskHandle_t m_owner{};
};
}
