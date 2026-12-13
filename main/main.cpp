#include "AppMem.hpp"
#include "esp_log.h"
#ifdef BABY_MONITOR
#include "AppAudio.hpp"
#include "AppEvents.hpp"
#include "AppRmaker.hpp"
#include "AppWeb.hpp"
#include "nvs_flash.h"
#endif

namespace {
app::AppMem app_mem;
#ifdef BABY_MONITOR
app::AppEvents app_events;
app::AppAudio app_audio{app_events};
app::AppRmaker app_rmaker{app_events};
app::AppWeb app_web{app_events, app_rmaker};
#endif
}

extern "C" void app_main()
{
    app_mem.hardware();
    app_mem.print();
#ifdef BABY_MONITOR
    const auto nvs = nvs_flash_init();
    if (nvs == ESP_OK) app_events.init();
    else ESP_LOGE("main", "NVS unavailable: %s", esp_err_to_name(nvs));

    const bool networkReady = nvs == ESP_OK && app_rmaker.init() == ESP_OK;
    const bool audioReady = app_audio.init([](bool crying) {
        app_rmaker.update(crying);
    });

    app_mem.print();
    if (networkReady) ESP_ERROR_CHECK_WITHOUT_ABORT(app_rmaker.start());
    if (audioReady && !app_audio.start()) ESP_LOGE("main", "Audio task startup failed");
#else
    ESP_LOGI("baby_monitor", "Milestone 1 - diagnostics only");
#endif

    const bool periodic = app_mem.monitor();
    auto last = xTaskGetTickCount();
    for (;;) {
#ifdef BABY_MONITOR
        app_rmaker.tick();
        app_web.tick();
        constexpr auto wait = pdMS_TO_TICKS(500);
#else
        const auto wait = periodic ? portMAX_DELAY : pdMS_TO_TICKS(10000);
#endif
        uint32_t flags = 0;
        xTaskNotifyWait(0, UINT32_MAX, &flags, wait);
        const auto now = xTaskGetTickCount();
        if ((flags & app::AppMem::sampleDue) || (!periodic && now - last >= pdMS_TO_TICKS(10000))) {
            last = now;
#ifdef BABY_MONITOR
            app_events.persist();
#endif
            app_mem.print();
        }
    }
}
