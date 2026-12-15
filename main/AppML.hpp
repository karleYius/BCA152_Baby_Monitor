#pragma once
#include <cstdint>
#include <cstddef>
namespace app {
class AppML {
public:
    static constexpr size_t samples = 16000;
    static int prepare(const int16_t* input, size_t offset, size_t n, float* out) {
        if (!input || !out || offset > samples || n > samples-offset) return -1;
        for (size_t i=0; i<n; ++i) out[i] = input[offset+i] / 32768.f;
        return 0;
    }
    static float classify(const int16_t* input, size_t n, float* noiseScore = nullptr);
};
}
