#pragma once
#include <cstdint>
#include <cstddef>

namespace app::audio {
constexpr size_t rate = 16000;
constexpr int bclk = 4, ws = 5, data = 6;
constexpr bool pinsValid(int b, int w, int d) {
    return b >= 0 && w >= 0 && d >= 0 && b != w && b != d && w != d;
}
static_assert(pinsValid(bclk, ws, data));

inline bool hasVariation(const int16_t* pcm, size_t count) {
    if (!pcm || count < 2) return false;
    for (size_t i = 1; i < count; ++i)
        if (pcm[i] != pcm[0]) return true;
    return false;
}

// A single sinusoid satisfies x[n-1]+x[n+1] = 2*cos(w)*x[n].
// Reject only near-exact fits (about -70 dB residual power), not speech-like
// mixtures. Treat these as unavailable input rather than inferring quiet.
inline bool usable(const int16_t* pcm, size_t count) {
    if (count != rate || !hasVariation(pcm, count)) return false;
    int64_t energy = 0, cross = 0;
    for (size_t i=1; i+1<count; ++i) {
        energy += int64_t(pcm[i])*pcm[i];
        cross += int64_t(pcm[i])*(pcm[i-1]+pcm[i+1]);
    }
    if (!energy) return false;
    const float coefficient = float(cross)/float(energy);
    const float limit = float(energy)*1e-7f;
    float residual = 0;
    for (size_t i=1; i+1<count; ++i) {
        const float error = pcm[i-1]+pcm[i+1] - coefficient*pcm[i];
        residual += error*error;
        if (residual > limit) return true;
    }
    return false;
}

struct Frame {
    int16_t pcm[rate];
    int64_t completed;
    uint32_t sequence;
};
// Philips I2S, 24 valid bits left-aligned in each 32-bit slot. L/R is low.
inline bool unpack(const int32_t* words, size_t pairs, int16_t* out, size_t remaining) {
    if (!words || !out || !pairs || pairs > remaining) return false;
    for (size_t i = 0; i < pairs; ++i)
        out[i] = static_cast<int16_t>(words[2*i] >> 16);
    return true;
}
} // namespace app::audio
