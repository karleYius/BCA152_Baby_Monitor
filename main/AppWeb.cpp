#include "esp_http_server.h"
#include "esp_netif.h"
#include "mdns.h"
#include "esp_log.h"
#include "AppRmaker.hpp"
#include "AppWeb.hpp"
#include "WebJson.hpp"
#include <cstring>
#include <initializer_list>

namespace app {
namespace {
extern const char html[] asm("_binary_index_html_start");
extern const char htmlEnd[] asm("_binary_index_html_end");
extern const char css[] asm("_binary_style_css_start");
extern const char cssEnd[] asm("_binary_style_css_end");
extern const char js[] asm("_binary_app_js_start");
extern const char jsEnd[] asm("_binary_app_js_end");
}

esp_err_t AppWeb::serve(httpd_req_t* req) {
    if (!m_cloud.lan()) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_sendstr(req, "Station offline");
    }
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_set_hdr(req, "Content-Security-Policy", "default-src 'self'; frame-ancestors 'none'; object-src 'none'");
    httpd_resp_set_hdr(req, "Referrer-Policy", "no-referrer");
    if (!strcmp(req->uri, "/")) return httpd_resp_send(req, html, htmlEnd-html);
    if (!strcmp(req->uri, "/style.css")) {
        httpd_resp_set_type(req, "text/css");
        return httpd_resp_send(req, css, cssEnd-css);
    }
    if (!strcmp(req->uri, "/app.js")) {
        httpd_resp_set_type(req, "application/javascript");
        return httpd_resp_send(req, js, jsEnd-js);
    }
    // The IDF server serializes these handlers on one service task.
    static char buffer[2304];
    auto n = web::encode(buffer, sizeof buffer, m_events.snapshot(), AppEvents::uptime(),
                    m_cloud.connected(), !strcmp(req->uri, "/api/history"));
    if (n < 0) return httpd_resp_send_500(req);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, buffer, n);
}

void AppWeb::tick() {
    esp_netif_ip_info_t info{};
    if (!m_cloud.lan() || esp_netif_get_ip_info(esp_netif_get_handle_from_ifkey("WIFI_STA_DEF"), &info) != ESP_OK) {
        address = 0;
        return;
    }
    if (!server) {
        httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
        cfg.stack_size = 5120;
        cfg.lru_purge_enable = true;
        cfg.max_open_sockets = 3;
        cfg.recv_wait_timeout = 3;
        cfg.send_wait_timeout = 3;
        if (httpd_start(&server, &cfg) != ESP_OK) {
            ESP_LOGE("web", "Cannot start server");
            server = nullptr;
            return;
        }
        for (const char* path : {"/", "/style.css", "/app.js", "/api/status", "/api/history"}) {
            httpd_uri_t route{};
            route.uri = path;
            route.method = HTTP_GET;
            route.user_ctx = this;
            route.handler = [](httpd_req_t* req) {
                return static_cast<AppWeb*>(req->user_ctx)->serve(req);
            };
            if (httpd_register_uri_handler(server, &route) != ESP_OK) {
                httpd_stop(server);
                server = nullptr;
                ESP_LOGE("web", "Cannot register %s", path);
                return;
            }
        }
    }
    const auto currentLease = m_cloud.lease();
    const bool wasAdvertised = discovery.advertised();
    const auto err = discovery.tick(AppEvents::uptime(),
        [] { return mdns_init(); },
        [] { return mdns_hostname_set("hush"); },
        [] { return mdns_service_add("Hush Baby Monitor", "_http", "_tcp", 80, nullptr, 0); });
    if (err) ESP_LOGW("web", "mDNS unavailable: %s, retry in 30 s", esp_err_to_name(err));
    if (address != info.ip.addr || lease != currentLease || wasAdvertised != discovery.advertised()) {
        address = info.ip.addr;
        lease = currentLease;
        printf("\n=== HUSH BABY MONITOR ===\nWi-Fi: Connected\nIP: " IPSTR
               "\nDashboard: %s\nFallback: http://" IPSTR "/\nRainMaker: %s\n"
               "Read-only access for anyone who can reach this device. Trusted LAN only.\n",
               IP2STR(&info.ip), discovery.advertised() ? "http://hush.local/" : "mDNS pending",
               IP2STR(&info.ip), m_cloud.status());
    }
}
}
