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
}
