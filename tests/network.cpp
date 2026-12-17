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
    assert(!sync.needsReport(false,true,true,0)); // MQTT up, params not ready
    assert(sync.needsReport(true,false,false,1)); // startup before any samples
    sync.accepted(false,1);
    assert(sync.needsReport(true,true,false,2));
    assert(sync.needsReport(true,true,false,3)); // failed request
    sync.accepted(true,3);
    assert(!sync.needsReport(true,true,false,7));
    assert(sync.needsReport(true,true,false,8));
    sync.accepted(true,8);
    assert(!sync.needsReport(true,true,false,67));
    assert(sync.needsReport(true,true,false,68));
    assert(sync.needsReport(true,false,false,68));
    sync.accepted(false,68);
    assert(!sync.needsReport(false,false,false,69));
    assert(sync.needsReport(true,false,false,69));
    sync.accepted(false,69);
    assert(sync.needsReport(true,false,true,69)); // quick reconnect or agent restart

    app::events::State s;
    assert(!s.monitoring(0));
    s.observe(.05,1);
    assert(s.fresh(5) && !s.fresh(6));
    s.observe(-1,2);
    assert(!s.valid && s.monitoring(2));
    s.observe(-1,6);
    assert(!s.monitoring(6));
    puts("PASS Wi-Fi backoff/reset, Monitoring startup/retry/reconnect and stale state");
}
