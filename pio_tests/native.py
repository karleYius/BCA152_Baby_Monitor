from pathlib import Path

Import("env")

# Production includes IDF headers. The existing host mocks supply their APIs.
stubs = Path(env.subst("$BUILD_DIR")) / "mock_include"
for header in """
    driver/i2s_std.h esp_heap_caps.h esp_timer.h esp_log.h nvs.h
    freertos/FreeRTOS.h freertos/queue.h freertos/task.h esp_event.h
    esp_rmaker_core.h esp_rmaker_common_events.h esp_wifi.h esp_random.h
    esp_check.h network_provisioning/manager.h network_provisioning/scheme_softap.h
""".split():
    path = stubs / header
    path.parent.mkdir(parents=True, exist_ok=True)
    if not path.exists():
        path.touch()

env.Append(CPPPATH=[str(stubs)], CXXFLAGS=["-std=gnu++20", "-UNDEBUG"])
