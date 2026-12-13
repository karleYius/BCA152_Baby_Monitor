set(app_sources main.cpp AppMem.cpp)
set(app_deps esp_hw_support esp_system esp_psram spi_flash heap freertos log esp_timer)
if(DEFINED ENV{BUILD_BABY_MONITOR})
    list(APPEND app_sources AppAudio.cpp AppML.cpp AppEvents.cpp AppRmaker.cpp AppWeb.cpp)
    list(APPEND app_deps ei esp_driver_i2s esp_rainmaker network_provisioning esp_wifi
         nvs_flash esp_event esp_netif rmaker_common_events esp_http_server mdns)
    set(assets "../web/index.html" "../web/app.js" "../web/style.css")
endif()

idf_component_register(SRCS ${app_sources} PRIV_REQUIRES ${app_deps} EMBED_FILES ${assets})
if(BABY_MONITOR)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE BABY_MONITOR=1)
endif()
