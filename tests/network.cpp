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

    app::Discovery discovery;
    int init=0,host=0,service=0;
    auto tick=[&](int now) {
        return discovery.tick(now,[&]{return ++init==1?1:0;},
            [&]{return ++host==1?2:0;},[&]{return ++service==1?3:0;});
    };
    assert(tick(0)==1 && !discovery.advertised());
    assert(tick(2)==0 && init==1);
    assert(tick(30)==2 && tick(60)==3 && tick(90)==0);
    assert(discovery.advertised());
    assert(tick(200)==0 && init==2 && host==2 && service==2);

    app::events::State s;
    s.observe(.05,1,0);
    assert(s.fresh(5) && !s.fresh(6));
    s.observe(-1,6,0);
    assert(!s.valid);
    puts("PASS Wi-Fi backoff/reset, Monitoring startup/retry/reconnect, mDNS stages and stale state");
}
