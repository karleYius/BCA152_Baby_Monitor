#pragma once
#include "AppEvents.hpp"
#include <cinttypes>

namespace app::web {
inline int encode(char* buf, size_t size, const events::State& s, int64_t now,
                  bool cloud, bool history, bool simulation = false) {
    if (!buf || !size) return -1;
    int used = snprintf(buf, size,
        "{\"uptime\":%" PRId64 ",\"valid\":%d,\"crying\":%d,\"score\":%.4f,"
        "\"total\":%" PRIu32 ",\"session\":%" PRIu32 ",\"cloud\":%d,"
        "\"missed\":%" PRIu32 ",\"simulation\":%d,\"events\":[",
        now, s.fresh(now), s.crying, s.score, s.total, s.session, cloud, s.failures, simulation);
    if (used < 0 || size_t(used) >= size) return -1;
    for (int i=0; i<s.count && (history || i==0); ++i) {
        auto& e = s.history[i];
        int n = snprintf(buf+used, size-used,
            "%s{\"at\":%" PRId64 ",\"epoch\":%" PRId64 ",\"duration\":%" PRId64 ",\"score\":%.4f}",
            i?",":"", e.at, e.epoch, e.duration, e.confidence);
        if (n < 0 || size_t(n) >= size-used) return -1;
        used += n;
    }
    if (size-used < 3) return -1;
    snprintf(buf+used, size-used, "]}");
    return used+2;
}
}
