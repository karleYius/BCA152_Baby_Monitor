// Exercise the production callbacks, connection scheduler and parameter reporting
// without starting a Wi-Fi driver or creating a cloud device.
#include <cassert>
#include <cstring>
#include <cstdint>
#include <vector>
#include <functional>

using esp_err_t=int;
using esp_event_base_t=int;
using TaskHandle_t=void*;
using esp_rmaker_param_t=int;
struct wifi_init_config_t {};
struct network_prov_mgr_config_t {int scheme;};
struct esp_rmaker_config_t {bool enable_time_sync;};
enum {ESP_OK,ESP_FAIL,ESP_ERR_NO_MEM,ESP_EVENT_ANY_ID,PROP_FLAG_READ,NETWORK_PROV_EVENT,
    NETWORK_PROV_WIFI_CRED_FAIL,NETWORK_PROV_END,RMAKER_COMMON_EVENT,RMAKER_MQTT_EVENT_CONNECTED,
    RMAKER_MQTT_EVENT_DISCONNECTED,RMAKER_EVENT,RMAKER_EVENT_STARTED,IP_EVENT,IP_EVENT_STA_GOT_IP,
    IP_EVENT_STA_LOST_IP,WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED,ESP_RMAKER_STATE_STARTED,
    WIFI_MODE_STA,WIFI_IF_STA,NETWORK_PROV_SECURITY_1,network_prov_scheme_softap,eSetBits};
#define ESP_RETURN_ON_ERROR(call,...) do { if ((call)!=ESP_OK) return ESP_FAIL; } while(0)
#define ESP_ERROR_CHECK_WITHOUT_ABORT(call) assert((call)==ESP_OK)
#define WIFI_INIT_CONFIG_DEFAULT() {}
#define ESP_LOGI(...) ((void)0)
#define ESP_LOGW(...) ((void)0)
#define ESP_LOGE(...) ((void)0)
static int connects, starts, alerts, registrations, state, healthParam, cryingParam;
static int64_t clockSeconds;
static std::vector<bool> health, crying;
static std::function<void(int,int)> handlers[32];
static void fire(int base,int id) {handlers[base](base,id);}
static void* xTaskGetCurrentTaskHandle() {return &state;}
static void xTaskNotify(void*,unsigned,int) {}
static int esp_netif_init() {return 0;}
static int esp_event_loop_create_default() {return 0;}
static bool esp_netif_create_default_wifi_sta() {return true;}
static bool esp_netif_create_default_wifi_ap() {return true;}
static int esp_wifi_init(wifi_init_config_t*) {return 0;}
static int esp_wifi_set_mode(int m) {assert(m==WIFI_MODE_STA);return 0;}
static int esp_wifi_get_mac(int,uint8_t*) {assert(false);return 1;}
static int esp_wifi_start() {++starts;return 0;}
static int esp_wifi_disconnect() {return 0;}
static int esp_wifi_connect() {return ++connects==1?ESP_FAIL:ESP_OK;}
static int esp_event_handler_register(int base,int,void (*fn)(void*,int,int,void*),void* arg) {
    handlers[base]=[=](int b,int i){fn(arg,b,i,nullptr);};
    return 0;
}
static unsigned esp_random() {return 0;}
static int network_prov_mgr_init(network_prov_mgr_config_t) {return 0;}
static int network_prov_mgr_is_wifi_provisioned(bool* p) {*p=true;return 0;}
static int network_prov_mgr_start_provisioning(int,char*,char*,void*) {assert(false);return 1;}
static int network_prov_mgr_reset_wifi_sm_state_on_failure() {assert(false);return 1;}
static int network_prov_mgr_deinit() {return 0;}
static int* esp_rmaker_node_init(esp_rmaker_config_t*,const char*,const char*) {++registrations;return &state;}
static int* esp_rmaker_device_create(const char*,const char*,void*) {return &state;}
static bool esp_rmaker_bool(bool b) {return b;}
static int* esp_rmaker_param_create(const char* name,const char*,bool initial,int flags) {
    assert(flags==PROP_FLAG_READ && !initial);
    return !strcmp(name,"Monitoring")?&healthParam:&cryingParam;
}
static int esp_rmaker_device_add_param(int*,int*) {return 0;}
static int esp_rmaker_device_assign_primary_param(int*,int*) {return 0;}
static int esp_rmaker_node_add_device(int*,int*) {return 0;}
static int esp_rmaker_start() {return 0;}
static int esp_rmaker_get_state() {return state;}
static bool localHealth, localCry, dirtyCry, dirtyHealth, dropReport, failReport;
static int esp_rmaker_param_update(int* p,bool b) {
    assert(state==ESP_RMAKER_STATE_STARTED);
    if (p==&healthParam) { localHealth=b; dirtyHealth=true; }
    else { assert(p==&cryingParam); localCry=b; dirtyCry=true; }
    return ESP_OK;
}
static int esp_rmaker_report_updated_params() {
    assert(dirtyHealth);
    if (!dropReport && !failReport) {
        health.push_back(localHealth);
        if (dirtyCry) crying.push_back(localCry);
    }
    dirtyHealth=dirtyCry=false;
    if (failReport) return ESP_FAIL;
    return ESP_OK;
}
static int esp_rmaker_raise_alert(const char* message) {
    assert(!strcmp(message,"Baby crying detected"));
    ++alerts;
    return ESP_OK;
}
#include "../main/AppRmaker.cpp"
static app::events::State sample;
static bool cryDuringSnapshot;
int64_t app::AppEvents::uptime() {return clockSeconds;}
app::events::State app::AppEvents::snapshot() {
    if (cryDuringSnapshot) {
        cryDuringSnapshot=false;
        sample.observe(.95,++clockSeconds);
    }
    if(!sample.fresh(clockSeconds)) sample.invalidate();
    return sample;
}
void app::AppEvents::failed() {assert(false);}

#ifndef BABY_MONITOR_UNITY
int main() {
    app::AppEvents events;
    app::AppRmaker r(events);
    assert(r.init()==ESP_OK && r.start()==ESP_OK);
    r.tick(); r.tick();
    assert(connects==1);
    clockSeconds=1;
    r.tick();
    fire(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);
    clockSeconds=2;
    r.tick();
    assert(connects==2);
    clockSeconds=3;
    r.tick();
    assert(connects==3);
    fire(IP_EVENT,IP_EVENT_STA_GOT_IP);
    fire(RMAKER_COMMON_EVENT,RMAKER_MQTT_EVENT_CONNECTED);
    sample.observe(.1,3);
    r.tick();
    assert(r.lease()==1 && !r.connected() && health.empty());
    state=ESP_RMAKER_STATE_STARTED;
    fire(RMAKER_EVENT,RMAKER_EVENT_STARTED);
    r.tick(); r.tick();
    assert(r.connected() && health.size()==1 && health.back());
    sample.observe(.95,3);
    // The audio task confirms crying just after the tick crosses a second.
    cryDuringSnapshot=true;
    r.tick(); r.tick();
    assert(crying.back() && alerts==1);
    fire(RMAKER_COMMON_EVENT,RMAKER_MQTT_EVENT_DISCONNECTED);
    r.tick();
    assert(!r.connected() && r.lease()==1);
    fire(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);
    r.tick();
    assert(!r.connected() && connects==4);
    fire(IP_EVENT,IP_EVENT_STA_GOT_IP);
    fire(RMAKER_COMMON_EVENT,RMAKER_MQTT_EVENT_CONNECTED);
    r.tick();
    assert(health.size()==3 && health.back() && alerts==1 && r.lease()==2);
    auto observe = [&](int second, float score) {
        clockSeconds=second;
        sample.observe(score,clockSeconds);
        r.tick();
    };
    observe(5,.1f); observe(6,.1f);
    assert(crying.back());
    observe(7,.1f);
    assert(!crying.back());
    observe(8,.95f); observe(9,.95f);
    assert(crying.back() && alerts==1); // still inside the cooldown
    clockSeconds=14;
    r.tick();
    assert(!health.back() && health.size()==6);
    observe(123,.95f);
    assert(health.back() && !crying.back());
    observe(124,.95f);
    assert(crying.back() && alerts==2); // exactly 120 s after the first alert
    observe(125,-1);
    assert(health.back()); // isolated bad frame
    observe(129,-1);
    assert(!health.back());
    dropReport=true; // local parameter updated, SDK returns OK, MQTT lost
    observe(130,.1f);
    assert(localHealth && !health.back());
    dropReport=false;
    for(int t=131;t<135;++t) observe(t,.1f);
    assert(!health.back());
    observe(135,.1f);
    assert(health.back());
    auto reports=health.size();
    fire(IP_EVENT,IP_EVENT_STA_GOT_IP);
    r.tick();
    assert(health.size()==++reports && health.back());
    fire(RMAKER_COMMON_EVENT,RMAKER_MQTT_EVENT_DISCONNECTED);
    fire(RMAKER_COMMON_EVENT,RMAKER_MQTT_EVENT_CONNECTED);
    r.tick();
    assert(health.size()==++reports && health.back());
    failReport=true;
    observe(140,-1);
    assert(health.back());
    failReport=false;
    r.tick();
    assert(!health.back() && alerts==2);
    assert(starts==1 && registrations==1);
    puts("PASS saved credentials, single driver start, Wi-Fi retry, MQTT readiness, resync, alert and stale Monitoring");
}
#endif
