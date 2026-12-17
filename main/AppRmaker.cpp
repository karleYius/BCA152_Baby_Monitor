#include "AppRmaker.hpp"
#include "esp_rmaker_core.h"
#include "esp_rmaker_common_events.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include "esp_random.h"
#include "esp_log.h"
#include "esp_check.h"
#include "network_provisioning/manager.h"
#include "network_provisioning/scheme_softap.h"
#include <atomic>
#include <cstdio>
#include <initializer_list>

namespace app {
constexpr char tag[] = "cloud";

void AppRmaker::onEvent(esp_event_base_t base, int32_t id) {
    if (base == NETWORK_PROV_EVENT) {
        if (id == NETWORK_PROV_WIFI_CRED_FAIL) {
            ESP_LOGW(tag, "Provisioning failed, retry Wi-Fi credentials");
            ESP_ERROR_CHECK_WITHOUT_ABORT(network_prov_mgr_reset_wifi_sm_state_on_failure());
        } else if (id == NETWORK_PROV_END) {
            ESP_ERROR_CHECK_WITHOUT_ABORT(network_prov_mgr_deinit());
            provisioning = false;
            reconnect = !ip.load();
        }
    } else if (base == RMAKER_COMMON_EVENT) {
        if (id == RMAKER_MQTT_EVENT_CONNECTED) {
            syncNeeded = true;
            mqtt = true;
            ESP_LOGI(tag, "RainMaker MQTT connected");
        } else if (id == RMAKER_MQTT_EVENT_DISCONNECTED) {
            mqtt = false;
            ESP_LOGW(tag, "RainMaker MQTT disconnected");
        }
    } else if (base == RMAKER_EVENT && id == RMAKER_EVENT_STARTED) {
        syncNeeded = true;
        ESP_LOGI(tag, "RainMaker parameters ready");
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        reconnect = false;
        ++leases;
        ip = true;
        ESP_LOGI(tag, "Wi-Fi connected, station IP acquired");
    } else if (base == IP_EVENT && id == IP_EVENT_STA_LOST_IP) {
        if (ip.exchange(false) && !provisioning) {
            ESP_LOGW(tag, "Station lost its IP, requesting a new connection");
            esp_wifi_disconnect();
            reconnect = true;
        }
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        if (ip.exchange(false)) ESP_LOGW(tag, "Wi-Fi disconnected");
        if (!provisioning) reconnect = true;
    }
}

esp_err_t AppRmaker::registerDevice() {
    esp_rmaker_config_t config{};
    config.enable_time_sync = true;
    auto node = esp_rmaker_node_init(&config, "Nursery", "Baby Monitor");
    if (!node) return ESP_FAIL;
    auto device = esp_rmaker_device_create("Baby Monitor", "esp.device.sensor", nullptr);
    cry = esp_rmaker_param_create("Baby crying", "esp.param.toggle", esp_rmaker_bool(false), PROP_FLAG_READ);
    health = esp_rmaker_param_create("Monitoring", "monitor.active", esp_rmaker_bool(false), PROP_FLAG_READ);
    if (!device || !cry || !health) return ESP_ERR_NO_MEM;
    ESP_RETURN_ON_ERROR(esp_rmaker_device_add_param(device, cry), tag, "Cry parameter");
    ESP_RETURN_ON_ERROR(esp_rmaker_device_add_param(device, health), tag, "Monitoring parameter");
    ESP_RETURN_ON_ERROR(esp_rmaker_device_assign_primary_param(device, cry), tag, "Primary");
    ESP_RETURN_ON_ERROR(esp_rmaker_node_add_device(node, device), tag, "Node");
    return ESP_OK;
}

bool AppRmaker::connected() const {
    return agent && mqtt && ip && esp_rmaker_get_state() == ESP_RMAKER_STATE_STARTED;
}

esp_err_t AppRmaker::init() {
    m_owner = xTaskGetCurrentTaskHandle();
    ESP_RETURN_ON_ERROR(esp_netif_init(), tag, "Netif");
    ESP_RETURN_ON_ERROR(esp_event_loop_create_default(), tag, "Event loop");
    if (!esp_netif_create_default_wifi_sta() || !esp_netif_create_default_wifi_ap()) return ESP_ERR_NO_MEM;
    wifi_init_config_t wifi = WIFI_INIT_CONFIG_DEFAULT();
    ESP_RETURN_ON_ERROR(esp_wifi_init(&wifi), tag, "Wi-Fi");
    auto handler = [](void* arg, esp_event_base_t base, int32_t id, void*) {
        static_cast<AppRmaker*>(arg)->onEvent(base, id);
    };
    for (auto base : {NETWORK_PROV_EVENT, IP_EVENT, WIFI_EVENT, RMAKER_COMMON_EVENT, RMAKER_EVENT}) {
        ESP_RETURN_ON_ERROR(esp_event_handler_register(base, ESP_EVENT_ANY_ID, handler, this), tag, "Handlers");
    }
    registered = registerDevice() == ESP_OK;
    return ESP_OK;
}

esp_err_t AppRmaker::start() {
    agent = registered && esp_rmaker_start() == ESP_OK;
    if (!agent) ESP_LOGE(tag, "RainMaker unavailable, continuing local monitoring");
    network_prov_mgr_config_t config{};
    config.scheme = network_prov_scheme_softap;
    ESP_RETURN_ON_ERROR(network_prov_mgr_init(config), tag, "Provisioning");
    bool saved = false;
    ESP_RETURN_ON_ERROR(network_prov_mgr_is_wifi_provisioned(&saved), tag, "Credentials");
    if (saved) {
        ESP_LOGI(tag, "Starting station with saved Wi-Fi credentials");
        ESP_RETURN_ON_ERROR(network_prov_mgr_deinit(), tag, "Deinit");
        ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_STA), tag, "Station");
        ESP_RETURN_ON_ERROR(esp_wifi_start(), tag, "Start");
        reconnect = true;
        return ESP_OK;
    }
    provisioning = true;
    uint8_t mac[6]{};
    ESP_RETURN_ON_ERROR(esp_wifi_get_mac(WIFI_IF_STA, mac), tag, "MAC");
    static char name[20], pop[17];
    snprintf(name, sizeof name, "PROV_%02X%02X%02X", mac[3], mac[4], mac[5]);
    snprintf(pop, sizeof pop, "%08lx%08lx", (unsigned long)esp_random(), (unsigned long)esp_random());
    ESP_RETURN_ON_ERROR(network_prov_mgr_start_provisioning(NETWORK_PROV_SECURITY_1, pop, name, nullptr),
                        tag, "SoftAP");
    // Pairing material is printed only on the local serial console.
    printf("RainMaker pairing: {\"ver\":\"v1\",\"name\":\"%s\",\"pop\":\"%s\",\"transport\":\"softap\"}\n", name, pop);
    return ESP_OK;
}

void AppRmaker::update(bool crying) {
    // Never block the inference task on MQTT. Re-read the latest state in tick()
    // so a delayed notification cannot publish a stale episode.
    if (m_owner) xTaskNotify(m_owner, crying ? 2u : 4u, eSetBits);
}

void AppRmaker::tick() {
    const auto retryTime = AppEvents::uptime();
    const auto leaseId = lease();
    const bool newLease = observedLease != leaseId;
    if (newLease) {
        observedLease = leaseId;
        retry.acquired();
    }
    if (!ip && !provisioning && retry.due(retryTime) && reconnect.exchange(false)) {
        const auto err = esp_wifi_connect();
        if (err != ESP_OK) reconnect = true;
        ESP_LOGI(tag, "Wi-Fi connect request: %s, retry interval %u s", esp_err_to_name(err), retry.delay);
        retry.attempted(retryTime);
    }
    auto s = m_events.snapshot();
    // A concurrent audio update may have crossed a second since the retry check.
    const auto now = AppEvents::uptime();
    const bool resync = syncNeeded.exchange(false) || newLease;
    const bool online = connected();
    if (resync) report.synced = false;
    const bool active = s.monitoring(now);
    const bool sendCry = report.needsStatus(s, online, now);
    if (monitoring.needsReport(online, active, resync, now) || sendCry) {
        // Mark both values before flushing so a crying transition also repairs
        // a missed Monitoring update, without triggering another alert.
        auto err = esp_rmaker_param_update(health, esp_rmaker_bool(active));
        if (err == ESP_OK && sendCry)
            err = esp_rmaker_param_update(cry, esp_rmaker_bool(s.crying));
        if (err == ESP_OK) err = esp_rmaker_report_updated_params();
        if (err == ESP_OK) {
            monitoring.accepted(active, now);
            if (sendCry) {
                report.synced = true;
                report.previous = s.crying;
            }
            ESP_LOGI(tag, "Monitoring=%s report submitted", active ? "true" : "false");
        } else {
            monitoring.submitted.reset();
            report.synced = false;
            ESP_LOGW(tag, "Monitoring=%s report failed: %s", active ? "true" : "false", esp_err_to_name(err));
        }
    }
    auto pending = report.handled != s.alerts;
    if (report.takeAlert(s, agent && ip && mqtt, AppEvents::uptime())) {
        auto err = esp_rmaker_raise_alert("Baby crying detected");
        if (err == ESP_OK) return;
        ESP_LOGW(tag, "Alert rejected: %s", esp_err_to_name(err));
    } else if (!pending) return;
    m_events.failed();
    ESP_LOGW(tag, "Alert missed, episode retained");
}
}
