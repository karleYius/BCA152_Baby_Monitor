#include <unity.h>
#define ESP_LOGE(...) ((void)0)
#include "../../main/AppML.cpp"

static int16_t pcm[app::AppML::samples];

void test_signed_scaling_and_window_bounds() {
    pcm[0] = INT16_MIN;
    pcm[1] = INT16_MAX;
    float output[2]{};
    TEST_ASSERT_EQUAL_INT(0, app::AppML::prepare(pcm, 0, 2, output));
    TEST_ASSERT_EQUAL_FLOAT(-1.f, output[0]);
    TEST_ASSERT_EQUAL_FLOAT(32767.f / 32768.f, output[1]);
    TEST_ASSERT_EQUAL_INT(-1, app::AppML::prepare(pcm, SIZE_MAX, 1, output));
    TEST_ASSERT_EQUAL_INT(-1, app::AppML::prepare(pcm, 15999, 2, output));
}

void test_reject_incomplete_window_before_classification() {
    float noise = 1.f;
    TEST_ASSERT_EQUAL_FLOAT(-1.f, app::AppML::classify(pcm, 15999, &noise));
    TEST_ASSERT_EQUAL_FLOAT(-1.f, noise);
}

void test_valid_mock_scores_forwarded_by_label() {
    float noise = -1.f;
    TEST_ASSERT_EQUAL_FLOAT(.91f, app::AppML::classify(pcm, 16000, &noise));
    TEST_ASSERT_EQUAL_FLOAT(.09f, noise);
}

void test_classifier_failure_bad_labels_and_invalid_probabilities() {
    for (fault = 1; fault <= 6; ++fault) {
        float noise = .09f;
        TEST_ASSERT_EQUAL_FLOAT(-1.f, app::AppML::classify(pcm, 16000, &noise));
        TEST_ASSERT_EQUAL_FLOAT(-1.f, noise);
    }
}

void setUp() {
    fault = 0;
    pcm[15999] = -16384;
}
void tearDown() {}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_signed_scaling_and_window_bounds);
    RUN_TEST(test_reject_incomplete_window_before_classification);
    RUN_TEST(test_valid_mock_scores_forwarded_by_label);
    RUN_TEST(test_classifier_failure_bad_labels_and_invalid_probabilities);
    return UNITY_END();
}
