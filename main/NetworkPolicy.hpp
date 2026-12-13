#pragma once
#include <cstdint>
#include <optional>

namespace app {
struct WifiRetry {
    int64_t next{};
    unsigned delay = 1;
    void acquired() { next = 0; delay = 1; }
    bool due(int64_t now) const { return now >= next; }
    void attempted(int64_t now) {
        next = now + delay;
        if (delay < 32) delay *= 2;
    }
};

// Calls run on the main task. Never cache an unreported initial false as synced.
struct MonitoringSync {
    std::optional<bool> reported;
    bool needsReport(bool ready, bool active, bool resync) {
        if (!ready || resync) reported.reset();
        return ready && reported != active;
    }
};

// Keep successful setup steps across retries and station reconnects. The IDF
// mDNS event handlers re-announce registered services on STA_GOT_IP.
class Discovery {
    enum class Stage { Init, Host, Service, Done };
    Stage stage = Stage::Init;
    int64_t retryAt{};
public:
    bool advertised() const { return stage == Stage::Done; }
    template<class Init, class Host, class Service>
    int tick(int64_t now, Init init, Host host, Service service) {
        if (advertised() || now < retryAt) return 0;
        int err = 0;
        if (stage == Stage::Init && !(err = init())) stage = Stage::Host;
        if (stage == Stage::Host && !(err = host())) stage = Stage::Service;
        if (stage == Stage::Service && !(err = service())) stage = Stage::Done;
        if (err) retryAt = now + 30;
        return err;
    }
};
}
