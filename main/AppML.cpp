#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#pragma GCC diagnostic ignored "-Wunused-variable"
#pragma GCC diagnostic ignored "-Wunused-function"
#include "edge-impulse-sdk/classifier/ei_run_classifier.h"
#pragma GCC diagnostic pop
#include "AppML.hpp"
#include "esp_log.h"
#include <cstring>
#include <cmath>

static_assert(EI_CLASSIFIER_FREQUENCY == 16000 && EI_CLASSIFIER_RAW_SAMPLE_COUNT == app::AppML::samples);
static_assert(EI_CLASSIFIER_LABEL_COUNT == 2);
#ifdef ESP_PLATFORM
static_assert(EI_CLASSIFIER_PROJECT_ID == 1191901 && EI_CLASSIFIER_PROJECT_DEPLOY_VERSION == 2);
static_assert(EI_CLASSIFIER_NN_INPUT_FRAME_SIZE == 6435 && EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME == 1);
static_assert(EI_CLASSIFIER_COMPILED == 1 && EI_CLASSIFIER_QUANTIZATION_ENABLED == 1);
static_assert(EI_CLASSIFIER_TFLITE_INPUT_DATATYPE == EI_CLASSIFIER_DATATYPE_INT8 &&
              EI_CLASSIFIER_TFLITE_OUTPUT_DATATYPE == EI_CLASSIFIER_DATATYPE_INT8);
#endif

float app::AppML::classify(const int16_t* input, size_t n, float* noiseScore) {
    if (noiseScore) *noiseScore = -1;
    if (!input || n != samples) return -1;
    signal_t signal{};
    signal.total_length = n;
    signal.get_data = [input](size_t offset, size_t length, float* out) {
        return prepare(input, offset, length, out);
    };
    ei_impulse_result_t result{};
    const auto err = run_classifier(&signal, &result, false);
    if (err != EI_IMPULSE_OK) {
        ESP_LOGE("ml", "Inference failed: %d", static_cast<int>(err));
        return -1;
    }
    auto& cry = result.classification[0];
    auto& noise = result.classification[1];
    if (!cry.label || !noise.label || strcmp(cry.label, "crying") || strcmp(noise.label, "noise"))
        return -1;
    if (!std::isfinite(cry.value) || !std::isfinite(noise.value) ||
        cry.value < 0 || cry.value > 1 || noise.value < 0 || noise.value > 1 ||
        std::abs(cry.value + noise.value - 1.f) > .02f) {
        ESP_LOGE("ml", "Invalid classifier probabilities");
        return -1;
    }
    if (noiseScore) *noiseScore = noise.value;
    return cry.value;
}
