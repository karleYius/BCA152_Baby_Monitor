#pragma once
#include <cstdint>
#include <cmath>
#include <cstdio>
#include <cstddef>

#include <mutex>
#include <optional>

namespace app::events {
struct Policy {
    float start = .80f, stop = .40f;
    unsigned positives = 2, negatives = 3;
    int64_t cooldown = 120; // seconds
};
struct State {
    Policy policy{};
    uint32_t total = 0, session = 0, alerts = 0, failures = 0;
    bool crying = false, valid = false;
    unsigned streak = 0;
    int64_t last = -1, lastAlert = -1;
    float score = 0;

    bool monitoring(int64_t now) const {
        // Only successful inference advances last. Tolerate an isolated rejected frame.
        return last >= 0 && now >= last && now - last <= 4;
    }
    bool fresh(int64_t now) const {
        return valid && monitoring(now);
    }
    void invalidate() {
        streak = 0;
        valid = false;
        crying = false;
    }
    void observe(float probability, int64_t now) {
        if (!std::isfinite(probability) || probability < 0 || probability > 1 || now < last) {
            invalidate();
            return;
        }
        if (!fresh(now)) invalidate();
        last = now;
        valid = true;
        score = probability;
        bool candidate = crying ? score <= policy.stop : score >= policy.start;
        streak = candidate ? streak + 1 : 0;
        if (streak < (crying ? policy.negatives : policy.positives)) return;
        streak = 0;
        crying = !crying;
        if (!crying) return;
        ++session;
        ++total;
        if (lastAlert < 0 || now - lastAlert >= policy.cooldown) {
            lastAlert = now;
            ++alerts;
        }
    }
};
struct Report {
    uint32_t handled = 0;
    bool synced = false, previous = false;
    bool needsStatus(const State& s, bool online, int64_t now) {
        if (!online || !s.fresh(now)) {
            synced = false;
            return false;
        }
        return !synced || previous != s.crying;
    }
    bool takeAlert(const State& s, bool online, int64_t now) {
        if (handled == s.alerts) return false;
        handled = s.alerts;
        return online && s.fresh(now) && s.crying;
    }
};
} // namespace app::events

namespace app {
class AppEvents {
public:
    void init();
    static int64_t uptime();
    std::optional<bool> observe(float score);
    events::State snapshot();
    void failed();
    void persist();

private:
    std::mutex lock;
    events::State current{};
    uint32_t storage{};
    uint32_t saved{};
};
}
