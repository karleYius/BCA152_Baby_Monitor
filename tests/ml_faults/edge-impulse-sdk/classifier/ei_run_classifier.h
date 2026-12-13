#pragma once
#include <functional>
#include <cstddef>
#include <cassert>

constexpr int EI_CLASSIFIER_FREQUENCY=16000;
constexpr int EI_CLASSIFIER_RAW_SAMPLE_COUNT=16000;
constexpr int EI_CLASSIFIER_LABEL_COUNT=2;
constexpr int EI_IMPULSE_OK=0;
struct signal_t {
    size_t total_length;
    std::function<int(size_t,size_t,float*)> get_data;
};
struct TestScore { const char* label; float value; };
struct ei_impulse_result_t { TestScore classification[2]; };

inline int fault;
inline int run_classifier(signal_t* signal, ei_impulse_result_t* out, bool) {
    assert(signal->total_length==16000);
    float probe[1];
    assert(!signal->get_data(15999,1,probe) && probe[0]==-.5f);
    assert(signal->get_data(16000,1,probe)<0);
    out->classification[0]={"crying",.91f};
    out->classification[1]={"noise",.09f};
    switch(fault) {
        case 1: return -1;
        case 2: out->classification[0].label=nullptr; break;
        case 3: out->classification[1].label="changed"; break;
        case 4: out->classification[0].value=__builtin_nanf(""); break;
        case 5: out->classification[1].value=.8f; break;
        case 6: out->classification[0].value=-1; break;
    }
    return EI_IMPULSE_OK;
}
