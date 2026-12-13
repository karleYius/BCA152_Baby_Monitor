// Host adapters for the production HTTP route registration and handlers.
#include <cassert>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>

using esp_err_t = int;
using TaskHandle_t = void*;
using esp_rmaker_param_t = void;
using esp_event_base_t = const char*;
using httpd_handle_t = void*;
constexpr int ESP_OK=0, HTTP_GET=1;
#define ESP_LOGE(...) ((void)0)
#define ESP_LOGW(...) ((void)0)
#define IPSTR "%d.%d.%d.%d"
#define IP2STR(ptr) 192,168,1,int((ptr)->addr)
#define HTTPD_DEFAULT_CONFIG() {}
struct httpd_config_t { int stack_size,lru_purge_enable,max_open_sockets,recv_wait_timeout,send_wait_timeout; };
struct httpd_req_t { const char* uri; void* user_ctx; std::string payload, status, mime; };
struct httpd_uri_t { const char* uri; int method; void* user_ctx; int (*handler)(httpd_req_t*); };
struct esp_netif_ip_info_t { struct {uint32_t addr;} ip; };
static std::map<std::string,httpd_uri_t> routes;
static int64_t now;
static bool local, online;
static unsigned leaseId, starts, mdns, services;
static int httpd_start(void** h,httpd_config_t*) { *h=&starts; ++starts; return ESP_OK; }
static void httpd_stop(void*) { assert(false); }
static int httpd_register_uri_handler(void*,httpd_uri_t* r) {
    assert(r->method==HTTP_GET);
    routes[r->uri]=*r;
    return ESP_OK;
}
static void httpd_resp_set_hdr(httpd_req_t*,const char*,const char*) {}
static void httpd_resp_set_status(httpd_req_t* r,const char* s) {r->status=s;}
static int httpd_resp_sendstr(httpd_req_t* r,const char* s) {r->payload=s;return ESP_OK;}
static int httpd_resp_send(httpd_req_t* r,const char* s,size_t n) {r->payload.assign(s,n);return ESP_OK;}
static int httpd_resp_send_500(httpd_req_t*) {return 500;}
static void httpd_resp_set_type(httpd_req_t* r,const char* t) {r->mime=t;}
static int esp_netif_get_handle_from_ifkey(const char*) {return 1;}
static int esp_netif_get_ip_info(int,esp_netif_ip_info_t* i) {i->ip.addr=40+leaseId;return ESP_OK;}
static int mdns_init() {++mdns;return ESP_OK;}
static int mdns_hostname_set(const char* h) {assert(!strcmp(h,"hush"));return ESP_OK;}
static int mdns_service_add(const char* name,const char* type,const char* proto,int port,void*,int) {
    assert(!strcmp(name,"Hush Baby Monitor") && !strcmp(type,"_http") && !strcmp(proto,"_tcp") && port==80);
    return ++services==1 ? -1 : ESP_OK;
}
#define ASSET(name) extern const char _binary_##name##_start[]={0}, _binary_##name##_end[]={0}
ASSET(index_html);
ASSET(style_css);
ASSET(app_js);
#include "../main/AppWeb.cpp"

bool app::AppRmaker::lan() const {return local;}
bool app::AppRmaker::connected() const {return online;}
const char* app::AppRmaker::status() const {return online?"Online":"Connecting";}
int64_t app::AppEvents::uptime() {return now;}
app::events::State app::AppEvents::snapshot() {
    app::events::State s;
    for(int i=0;i<7;i++) s.observe(i%5<2?.95f:.05f,now-6+i,0);
    return s;
}
static httpd_req_t get(const char* uri) {
    auto& h=routes.at(uri);
    httpd_req_t req{uri,h.user_ctx,"","",""};
    assert(h.handler(&req)==ESP_OK);
    return req;
}
int main() {
    app::AppEvents events;
    app::AppRmaker cloud(events);
    app::AppWeb web(events,cloud);
    now=10;
    web.tick();
    assert(routes.empty());
    local=true;
    web.tick();
    assert(routes.size()==5 && routes.count("/") && routes.count("/style.css") && routes.count("/app.js"));
    assert(mdns==1 && services==1);
    auto live=get("/api/status");
    auto history=get("/api/history");
    assert(live.mime=="application/json" && history.mime==live.mime);
    assert(live.payload.find("\"cloud\":0")!=std::string::npos);
    assert(history.payload.find("\"crying\":1")!=std::string::npos && history.payload.size()>live.payload.size());
    local=false;
    web.tick();
    assert(get("/api/status").status.find("503")==0);
    ++leaseId;
    local=true;
    now+=31;
    online=true;
    web.tick();
    web.tick();
    assert(starts==1 && mdns==1 && services==2);
    assert(get("/api/history").payload.find("\"cloud\":1")!=std::string::npos);
    puts("PASS read-only Hush handlers, local access without cloud/mDNS, link loss and service recovery");
}
