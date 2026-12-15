#include "../main/NetworkPolicy.hpp"
#include "../main/AppEvents.hpp"
#include <cassert>
#include <cstdio>

int main() {
    app::WifiRetry retry;
    int64_t t=0;
    for (auto delay : {1,2,4,8,16,32,32}) {
        assert(retry.due(t));
        retry.attempted(t);
        t+=delay;
        assert(!retry.due(t-1));
    }
    retry.acquired();
    assert(retry.due(0) && retry.delay==1);

    app::MonitoringSync sync;
    assert(!sync.needsReport(false,true,true)); // MQTT up, params not ready
    assert(sync.needsReport(true,true,false));
    assert(sync.needsReport(true,true,false)); // failed request
    sync.reported=true;
    assert(!sync.needsReport(true,true,false));
    assert(sync.needsReport(true,false,false));
    sync.reported=false;
    assert(!sync.needsReport(false,false,false));
    assert(sync.needsReport(true,false,false));
    sync.reported=false;
    assert(sync.needsReport(true,false,true)); // quick reconnect or agent restart

    app::events::State s;
    s.observe(.05,1);
    assert(s.fresh(5) && !s.fresh(6));
    s.observe(-1,6);
    assert(!s.valid);
    puts("PASS Wi-Fi backoff/reset, Monitoring startup/retry/reconnect and stale state");
}
