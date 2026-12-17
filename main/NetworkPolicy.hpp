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

// An accepted SDK report is not a delivery acknowledgement. Reassert the
// state shortly after each change, then periodically while connected.
struct MonitoringSync {
    std::optional<bool> submitted;
    int64_t refreshAt{};
    bool needsReport(bool ready, bool active, bool resync, int64_t now) {
        if (!ready || resync) submitted.reset();
        return ready && (submitted != active || now >= refreshAt);
    }
    void accepted(bool active, int64_t now) {
        refreshAt = now + (submitted != active ? 5 : 60);
        submitted = active;
    }
};
}
