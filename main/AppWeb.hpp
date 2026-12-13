#pragma once
#include "esp_http_server.h"
#include <cstdint>
#include "NetworkPolicy.hpp"

namespace app {
class AppEvents;
class AppRmaker;

class AppWeb {
public:
    AppWeb(AppEvents& events, const AppRmaker& cloud) : m_events(events), m_cloud(cloud) {}
    void tick();

private:
    AppEvents& m_events;
    const AppRmaker& m_cloud;
    Discovery discovery;
    unsigned lease{};
    httpd_handle_t server{};
    uint32_t address{};
    esp_err_t serve(httpd_req_t* req);
};
}
