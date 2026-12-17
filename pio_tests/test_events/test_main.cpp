#include <unity.h>
#include "../../main/AppEvents.hpp"
using app::events::State;

void test_two_consecutive_scores_at_activation_threshold() {
    State s;
    s.observe(.9f, 0);
    s.observe(.79f, 1);
    s.observe(.8f, 2);
    TEST_ASSERT_FALSE(s.crying);
    s.observe(.8f, 3);
    TEST_ASSERT_TRUE(s.crying);
}

void test_clearance_requires_three_consecutive_low_scores() {
    State s;
    s.observe(.9f, 0);
    s.observe(.9f, 1);
    s.observe(.4f, 2);
    s.observe(.41f, 3);
    s.observe(.4f, 4);
    s.observe(.4f, 5);
    TEST_ASSERT_TRUE(s.crying);
    s.observe(.4f, 6);
    TEST_ASSERT_FALSE(s.crying);
}

void test_invalid_or_stale_sample_breaks_streak() {
    State s;
    s.observe(.95f, 0);
    s.observe(NAN, 1);
    TEST_ASSERT_FALSE(s.valid);
    s.observe(.95f, 2);
    TEST_ASSERT_FALSE(s.crying);
    s.observe(.95f, 7);
    TEST_ASSERT_FALSE(s.crying);
}

void test_episode_counts_and_120_second_alert_boundary() {
    State s;
    s.total = 10;
    for (int t = 0; t < 125; ++t) {
        s.observe(t % 5 < 2 ? .95f : .1f, t);
        TEST_ASSERT_EQUAL_UINT32(t < 1 ? 0 : t < 121 ? 1 : 2, s.alerts);
    }
    TEST_ASSERT_EQUAL_UINT32(25, s.session);
    TEST_ASSERT_EQUAL_UINT32(35, s.total);
}

void setUp() {}
void tearDown() {}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_two_consecutive_scores_at_activation_threshold);
    RUN_TEST(test_clearance_requires_three_consecutive_low_scores);
    RUN_TEST(test_invalid_or_stale_sample_breaks_streak);
    RUN_TEST(test_episode_counts_and_120_second_alert_boundary);
    return UNITY_END();
}
