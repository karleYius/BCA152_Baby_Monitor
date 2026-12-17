#include <unity.h>
#define BABY_MONITOR_UNITY
#include "../../tests/rainmaker_host.cpp"

static void startStation(app::AppRmaker& cloud) {
    TEST_ASSERT_EQUAL_INT(ESP_OK, cloud.init());
    TEST_ASSERT_EQUAL_INT(ESP_OK, cloud.start());
    fire(IP_EVENT, IP_EVENT_STA_GOT_IP);
    fire(RMAKER_COMMON_EVENT, RMAKER_MQTT_EVENT_CONNECTED);
}

static void ready() {
    state = ESP_RMAKER_STATE_STARTED;
    fire(RMAKER_EVENT, RMAKER_EVENT_STARTED);
}

void test_monitoring_waits_for_ready_parameters() {
    app::AppEvents events;
    app::AppRmaker cloud(events);
    startStation(cloud);
    sample.observe(.1f, 0);
    cloud.tick();
    TEST_ASSERT_TRUE(health.empty());
    ready();
    cloud.tick();
    TEST_ASSERT_EQUAL_UINT(1, health.size());
    TEST_ASSERT_TRUE(health.back());
}

void test_mqtt_reconnect_resyncs_without_duplicate_alert() {
    app::AppEvents events;
    app::AppRmaker cloud(events);
    startStation(cloud);
    ready();
    sample.observe(.95f, 0);
    sample.observe(.95f, ++clockSeconds);
    cloud.tick();
    TEST_ASSERT_EQUAL_INT(1, alerts);
    fire(RMAKER_COMMON_EVENT, RMAKER_MQTT_EVENT_DISCONNECTED);
    cloud.tick();
    TEST_ASSERT_FALSE(cloud.connected());
    fire(RMAKER_COMMON_EVENT, RMAKER_MQTT_EVENT_CONNECTED);
    cloud.tick();
    TEST_ASSERT_EQUAL_UINT(2, crying.size());
    TEST_ASSERT_TRUE(crying.back());
    TEST_ASSERT_EQUAL_INT(1, alerts);
}

void test_dropped_monitoring_report_recovers_and_stale_audio_reports_false() {
    app::AppEvents events;
    app::AppRmaker cloud(events);
    startStation(cloud);
    ready();
    dropReport = true;
    sample.observe(.1f, 0);
    cloud.tick();
    TEST_ASSERT_TRUE(localHealth);
    TEST_ASSERT_TRUE(health.empty());
    dropReport = false;
    for (clockSeconds = 1; clockSeconds <= 5; ++clockSeconds) {
        sample.observe(.1f, clockSeconds);
        cloud.tick();
    }
    TEST_ASSERT_EQUAL_UINT(1, health.size());
    TEST_ASSERT_TRUE(health.back());
    clockSeconds = 10;
    failReport = true;
    cloud.tick();
    TEST_ASSERT_TRUE(health.back());
    failReport = false;
    cloud.tick();
    TEST_ASSERT_EQUAL_UINT(2, health.size());
    TEST_ASSERT_FALSE(health.back());
}

void setUp() {
    sample = {};
    clockSeconds = connects = starts = registrations = state = alerts = 0;
    localHealth = localCry = dirtyHealth = dirtyCry = false;
    dropReport = failReport = cryDuringSnapshot = false;
    health.clear();
    crying.clear();
}
void tearDown() {}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_monitoring_waits_for_ready_parameters);
    RUN_TEST(test_mqtt_reconnect_resyncs_without_duplicate_alert);
    RUN_TEST(test_dropped_monitoring_report_recovers_and_stale_audio_reports_false);
    return UNITY_END();
}
