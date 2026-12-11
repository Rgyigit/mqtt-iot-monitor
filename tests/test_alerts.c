
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "alerts.h"

static void test_no_alert(void)
{
    Telemetry data = {
        .temperature = 25.0,
        .humidity = 60.0,
        .battery = 85.0
    };

    Alert alerts[MAX_ALERTS];
    size_t count = alerts_check(&data, alerts);

    assert(count == 0);

    printf("[PASS] No alert\n");
}

static void test_high_temperature(void)
{
    Telemetry data = {
        .temperature = 35.0,
        .humidity = 60.0,
        .battery = 85.0
    };

    Alert alerts[MAX_ALERTS];
    size_t count = alerts_check(&data, alerts);

    assert(count == 1);
    assert(strcmp(alerts[0].type, "HIGH_TEMPERATURE") == 0);
    assert(alerts[0].value == 35.0);

    printf("[PASS] High temperature\n");
}

static void test_high_humidity(void)
{
    Telemetry data = {
        .temperature = 25.0,
        .humidity = 85.0,
        .battery = 85.0
    };

    Alert alerts[MAX_ALERTS];
    size_t count = alerts_check(&data, alerts);

    assert(count == 1);
    assert(strcmp(alerts[0].type, "HIGH_HUMIDITY") == 0);
    assert(alerts[0].value == 85.0);

    printf("[PASS] High humidity\n");
}

static void test_low_battery(void)
{
    Telemetry data = {
        .temperature = 25.0,
        .humidity = 60.0,
        .battery = 15.0
    };

    Alert alerts[MAX_ALERTS];
    size_t count = alerts_check(&data, alerts);

    assert(count == 1);
    assert(strcmp(alerts[0].type, "LOW_BATTERY") == 0);
    assert(alerts[0].value == 15.0);

    printf("[PASS] Low battery\n");
}

static void test_multiple_alerts(void)
{
    Telemetry data = {
        .temperature = 35.0,
        .humidity = 85.0,
        .battery = 15.0
    };

    Alert alerts[MAX_ALERTS];
    size_t count = alerts_check(&data, alerts);

    assert(count == 3);

    assert(strcmp(alerts[0].type, "HIGH_TEMPERATURE") == 0);
    assert(strcmp(alerts[1].type, "HIGH_HUMIDITY") == 0);
    assert(strcmp(alerts[2].type, "LOW_BATTERY") == 0);

    assert(alerts[0].value == 35.0);
    assert(alerts[1].value == 85.0);
    assert(alerts[2].value == 15.0);

    printf("[PASS] Multiple alerts\n");
}

static void test_threshold_boundaries(void)
{
    Telemetry data = {
        .temperature = 30.0,
        .humidity = 80.0,
        .battery = 20.0
    };

    Alert alerts[MAX_ALERTS];
    size_t count = alerts_check(&data, alerts);

    assert(count == 0);

    printf("[PASS] Exact threshold boundaries\n");
}

static void test_near_safe_thresholds(void)
{
    Telemetry data = {
        .temperature = 29.9,
        .humidity = 79.9,
        .battery = 20.1
    };

    Alert alerts[MAX_ALERTS];
    size_t count = alerts_check(&data, alerts);

    assert(count == 0);

    printf("[PASS] Near thresholds - safe values\n");
}

static void test_near_unsafe_thresholds(void)
{
    Telemetry data = {
        .temperature = 30.1,
        .humidity = 80.1,
        .battery = 19.9
    };

    Alert alerts[MAX_ALERTS];
    size_t count = alerts_check(&data, alerts);

    assert(count == 3);

    printf("[PASS] Near thresholds - unsafe values\n");
}

void run_alert_tests(void)
{
    printf("\n--- Alert Tests ---\n");

    test_no_alert();
    test_high_temperature();
    test_high_humidity();
    test_low_battery();
    test_multiple_alerts();
    test_threshold_boundaries();
    test_near_safe_thresholds();
    test_near_unsafe_thresholds();
}
