#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "telemetry.h"

static void test_valid_json(void)
{
    const char *json =
        "{\"device_id\":\"sensor_01\","
        "\"temperature\":24.5,"
        "\"humidity\":56.2,"
        "\"battery\":85,"
        "\"timestamp\":1794301200}";

    Telemetry data;

    bool result = telemetry_parse(json, strlen(json), &data);

    assert(result);
    assert(strcmp(data.device_id, "sensor_01") == 0);
    assert(data.temperature == 24.5);
    assert(data.humidity == 56.2);
    assert(data.battery == 85.0);
    assert(data.timestamp == 1794301200);

    printf("[PASS] Valid JSON parsing\n");
}

static void expect_invalid(const char *json, const char *test_name)
{
    Telemetry data;

    bool result = telemetry_parse(json, strlen(json), &data);

    assert(!result);

    printf("[PASS] %s\n", test_name);
}

static void test_malformed_json(void)
{
    expect_invalid(
        "{invalid json}",
        "Malformed JSON rejected"
    );
}

static void test_missing_device_id(void)
{
    expect_invalid(
        "{\"temperature\":25,"
        "\"humidity\":60,"
        "\"battery\":85,"
        "\"timestamp\":1794301200}",
        "Missing device ID rejected"
    );
}

static void test_missing_temperature(void)
{
    expect_invalid(
        "{\"device_id\":\"sensor_01\","
        "\"humidity\":60,"
        "\"battery\":85,"
        "\"timestamp\":1794301200}",
        "Missing temperature rejected"
    );
}

static void test_missing_timestamp(void)
{
    expect_invalid(
        "{\"device_id\":\"sensor_01\","
        "\"temperature\":25,"
        "\"humidity\":60,"
        "\"battery\":85}",
        "Missing timestamp rejected"
    );
}

static void test_wrong_data_type(void)
{
    expect_invalid(
        "{\"device_id\":\"sensor_01\","
        "\"temperature\":\"25\","
        "\"humidity\":60,"
        "\"battery\":85,"
        "\"timestamp\":1794301200}",
        "Invalid data type rejected"
    );
}

static void test_invalid_humidity(void)
{
    expect_invalid(
        "{\"device_id\":\"sensor_01\","
        "\"temperature\":25,"
        "\"humidity\":101,"
        "\"battery\":85,"
        "\"timestamp\":1794301200}",
        "Humidity above 100 rejected"
    );

    expect_invalid(
        "{\"device_id\":\"sensor_01\","
        "\"temperature\":25,"
        "\"humidity\":-1,"
        "\"battery\":85,"
        "\"timestamp\":1794301200}",
        "Negative humidity rejected"
    );
}

static void test_invalid_battery(void)
{
    expect_invalid(
        "{\"device_id\":\"sensor_01\","
        "\"temperature\":25,"
        "\"humidity\":60,"
        "\"battery\":101,"
        "\"timestamp\":1794301200}",
        "Battery above 100 rejected"
    );

    expect_invalid(
        "{\"device_id\":\"sensor_01\","
        "\"temperature\":25,"
        "\"humidity\":60,"
        "\"battery\":-1,"
        "\"timestamp\":1794301200}",
        "Negative battery rejected"
    );
}

static void test_empty_device_id(void)
{
    expect_invalid(
        "{\"device_id\":\"\","
        "\"temperature\":25,"
        "\"humidity\":60,"
        "\"battery\":85,"
        "\"timestamp\":1794301200}",
        "Empty device ID rejected"
    );
}

static void test_oversized_device_id(void)
{
    char device_id[DEVICE_ID_MAX_LENGTH + 1];

    memset(device_id, 'a', DEVICE_ID_MAX_LENGTH);
    device_id[DEVICE_ID_MAX_LENGTH] = '\0';

    char json[512];

    snprintf(json, sizeof(json),
             "{\"device_id\":\"%s\","
             "\"temperature\":25,"
             "\"humidity\":60,"
             "\"battery\":85,"
             "\"timestamp\":1794301200}",
             device_id);

    expect_invalid(json, "Oversized device ID rejected");
}

static void test_invalid_timestamp(void)
{
    expect_invalid(
        "{\"device_id\":\"sensor_01\","
        "\"temperature\":25,"
        "\"humidity\":60,"
        "\"battery\":85,"
        "\"timestamp\":-1}",
        "Negative timestamp rejected"
    );

    expect_invalid(
        "{\"device_id\":\"sensor_01\","
        "\"temperature\":25,"
        "\"humidity\":60,"
        "\"battery\":85,"
        "\"timestamp\":123.5}",
        "Fractional timestamp rejected"
    );
}

static void test_empty_payload(void)
{
    expect_invalid("", "Empty payload rejected");
}

static void test_null_payload(void)
{
    Telemetry data;

    bool result = telemetry_parse(NULL, 0, &data);

    assert(!result);

    printf("[PASS] NULL payload rejected\n");
}

static void test_trailing_garbage(void)
{
    expect_invalid(
        "{\"device_id\":\"sensor_01\","
        "\"temperature\":25,"
        "\"humidity\":60,"
        "\"battery\":85,"
        "\"timestamp\":1794301200}garbage",
        "Trailing garbage rejected"
    );
}

void run_telemetry_tests(void)
{
    printf("\n--- Telemetry Tests ---\n");

    test_valid_json();
    test_malformed_json();
    test_missing_device_id();
    test_missing_temperature();
    test_missing_timestamp();
    test_wrong_data_type();
    test_invalid_humidity();
    test_invalid_battery();
    test_empty_device_id();
    test_oversized_device_id();
    test_invalid_timestamp();
    test_empty_payload();
    test_null_payload();
    test_trailing_garbage();
}
