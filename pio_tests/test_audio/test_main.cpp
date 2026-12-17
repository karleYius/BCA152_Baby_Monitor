#include <unity.h>
#define BABY_MONITOR_UNITY
#include "../../tests/audio_faults.cpp"

static void checkFailure(int stage) {
    fail = stage;
    requested = 0;
    app::AppEvents events;
    app::AppAudio audio(events);
    const bool initialized = audio.init([](bool) {});
    TEST_ASSERT_EQUAL(stage >= 8, initialized);
    TEST_ASSERT_FALSE(audio.start());
    TEST_ASSERT_FALSE(notified);
    TEST_ASSERT_EQUAL_INT(0, channels);
    TEST_ASSERT_EQUAL_INT(0, queues);
    TEST_ASSERT_EQUAL_INT(0, buffers);
    if (stage == 10) TEST_ASSERT_NULL(runCapture);
}

void test_queue_and_frame_allocation_cleanup() {
    for (int stage = 1; stage <= 4; ++stage) checkFailure(stage);
}

void test_i2s_initialization_and_enable_cleanup() {
    for (int stage = 5; stage <= 8; ++stage) checkFailure(stage);
}

void test_task_creation_failure_stops_capture() {
    checkFailure(9);
    checkFailure(10);
}

void test_unpack_signed_left_channel_and_reject_overrun() {
    const int32_t words[] = {INT32_MIN, 42, INT32_MAX, -1, -65536, 0};
    int16_t out[3]{};
    const int16_t expected[] = {-32768, 32767, -1};
    TEST_ASSERT_FALSE(app::audio::unpack(words, 3, out, 2));
    TEST_ASSERT_TRUE(app::audio::unpack(words, 3, out, 3));
    for (int i = 0; i < 3; ++i) TEST_ASSERT_EQUAL_INT16(expected[i], out[i]);
}

void test_partial_read_discarded_before_five_full_windows() {
    fail = requested = reads = classifications = transitions = logged = 0;
    app::AppEvents events;
    events.init();
    app::AppAudio audio(events);
    TEST_ASSERT_TRUE(audio.init([](bool active) {
        TEST_ASSERT_EQUAL(transitions == 0, active);
        ++transitions;
    }));
    TEST_ASSERT_TRUE(audio.start());
    TEST_ASSERT_TRUE(notified);
    try { runCapture(taskArg); } catch (const Stop&) {}
    TEST_ASSERT_EQUAL_INT(502, reads);
    TEST_ASSERT_EQUAL_INT(5, classifications);
    TEST_ASSERT_EQUAL_INT(5, logged);
    TEST_ASSERT_EQUAL_INT(2, transitions);
    TEST_ASSERT_EQUAL_UINT32(1, events.snapshot().alerts);
}

void setUp() {}
void tearDown() {}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_queue_and_frame_allocation_cleanup);
    RUN_TEST(test_i2s_initialization_and_enable_cleanup);
    RUN_TEST(test_task_creation_failure_stops_capture);
    RUN_TEST(test_unpack_signed_left_channel_and_reject_overrun);
    RUN_TEST(test_partial_read_discarded_before_five_full_windows);
    return UNITY_END();
}
