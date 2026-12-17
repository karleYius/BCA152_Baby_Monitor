#include <unity.h>
#include "../../main/NetworkPolicy.hpp"
#include "../../main/AppEvents.hpp"

void test_wifi_backoff_doubles_caps_and_resets() {
    app::WifiRetry retry;
    int now = 0;
    for (int delay : {1, 2, 4, 8, 16, 32, 32}) {
        TEST_ASSERT_TRUE(retry.due(now));
        retry.attempted(now);
        now += delay;
        TEST_ASSERT_FALSE(retry.due(now - 1));
        TEST_ASSERT_TRUE(retry.due(now));
    }
    retry.acquired();
    TEST_ASSERT_TRUE(retry.due(0));
    TEST_ASSERT_EQUAL_UINT(1, retry.delay);
}

void test_monitoring_tolerates_one_bad_frame_then_expires() {
    app::events::State s;
    TEST_ASSERT_FALSE(s.monitoring(0));
    s.observe(.1f, 1);
    s.observe(-1, 2);
    TEST_ASSERT_FALSE(s.fresh(2));
    TEST_ASSERT_TRUE(s.monitoring(5));
    TEST_ASSERT_FALSE(s.monitoring(6));
}

void test_monitoring_refresh_and_forced_resync() {
    app::MonitoringSync sync;
    TEST_ASSERT_FALSE(sync.needsReport(false, true, false, 0));
    TEST_ASSERT_TRUE(sync.needsReport(true, true, false, 1));
    sync.accepted(true, 1);
    TEST_ASSERT_FALSE(sync.needsReport(true, true, false, 5));
    TEST_ASSERT_TRUE(sync.needsReport(true, true, false, 6));
    sync.accepted(true, 6);
    TEST_ASSERT_FALSE(sync.needsReport(true, true, false, 65));
    TEST_ASSERT_TRUE(sync.needsReport(true, true, false, 66));
    sync.accepted(true, 66);
    TEST_ASSERT_TRUE(sync.needsReport(true, true, true, 67));
}

void test_offline_alert_is_not_replayed() {
    app::events::State s;
    app::events::Report report;
    s.observe(.9f, 1);
    s.observe(.9f, 2);
    TEST_ASSERT_EQUAL_UINT32(1, s.alerts);
    TEST_ASSERT_FALSE(report.takeAlert(s, false, 2));
    TEST_ASSERT_FALSE(report.takeAlert(s, true, 3));
}

void setUp() {}
void tearDown() {}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_wifi_backoff_doubles_caps_and_resets);
    RUN_TEST(test_monitoring_tolerates_one_bad_frame_then_expires);
    RUN_TEST(test_monitoring_refresh_and_forced_resync);
    RUN_TEST(test_offline_alert_is_not_replayed);
    return UNITY_END();
}
