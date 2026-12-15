#include "AppEvents.hpp"
#include "esp_timer.h"
#include "esp_log.h"
#include "nvs.h"
#include <ctime>
#include <mutex>

namespace app {
int64_t AppEvents::uptime() { return esp_timer_get_time() / 1000000; }

void AppEvents::init() {
    auto err = nvs_open("episodes", NVS_READWRITE, &storage);
    if (err == ESP_OK) {
        err = nvs_get_u32(storage, "total", &saved);
        if (err == ESP_ERR_NVS_NOT_FOUND) err = ESP_OK;
        if (err != ESP_OK) nvs_close(storage);
    }
    if (err != ESP_OK) {
        ESP_LOGE("events", "Totals unavailable: %s", esp_err_to_name(err));
        storage = 0;
    }
    current.total = saved;
}

std::optional<bool> AppEvents::observe(float score) {
    auto epoch = time(nullptr);
    std::lock_guard guard(lock);
    const bool previous = current.crying;
    current.observe(score, uptime(), epoch >= 1704067200 ? epoch : 0);
    if (current.valid && current.crying != previous) return current.crying;
    return std::nullopt;
}

events::State AppEvents::snapshot() {
    std::lock_guard guard(lock);
    if (!current.fresh(uptime())) current.invalidate();
    return current;
}
void AppEvents::failed() {
    std::lock_guard guard(lock);
    ++current.failures;
}
void AppEvents::persist() {
    auto total = snapshot().total;
    if (!storage || total == saved) return;
    if (nvs_set_u32(storage, "total", total) == ESP_OK && nvs_commit(storage) == ESP_OK)
        saved = total;
    else ESP_LOGE("events", "Could not persist episode counter");
}
}
