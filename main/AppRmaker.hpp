#pragma once
#include "AppEvents.hpp"
#include "NetworkPolicy.hpp"
#include "esp_event.h"
#include "esp_rmaker_core.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <atomic>

namespace app {
class AppRmaker {
public:
    explicit AppRmaker(AppEvents& events) : m_events(events) {}
    esp_err_t init();
    esp_err_t start();
    void update(bool crying);
    void tick();
    bool connected() const;
    bool lan() const;
    unsigned lease() const { return leases.load(); }
    const char* status() const;

private:
    AppEvents& m_events;
    TaskHandle_t m_owner{};
    std::atomic_bool ip{}, mqtt{}, provisioning{}, reconnect{}, syncNeeded{};
    esp_rmaker_param_t *cry{}, *health{};
    events::Report report{};
    bool agent{}, registered{};
    std::atomic_uint leases{};
    unsigned observedLease{};
    WifiRetry retry;
    MonitoringSync monitoring;
    esp_err_t registerDevice();
    void onEvent(esp_event_base_t base, int32_t id);
};
}
