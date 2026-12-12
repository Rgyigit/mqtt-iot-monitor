#include "test_common.h"

#define VALID "{\"device_id\":\"sensor_01\",\"temperature\":24.5,\"humidity\":56.2,\"battery\":85,\"timestamp\":123}"
#define WITH_ID(id) "{\"device_id\":\"" id "\",\"temperature\":24.5,\"humidity\":56.2,\"battery\":85,\"timestamp\":123}"
#define FIELDS(t,h,b,ts) "{\"device_id\":\"sensor_01\",\"temperature\":" t ",\"humidity\":" h ",\"battery\":" b ",\"timestamp\":" ts "}"

static void reject_bytes(const char *name, const char *payload, size_t length,
                         const char *expected)
{
    Telemetry data = sample_telemetry();
    const char *error = NULL;
    bool ok = telemetry_parse(payload, length, &data, &error);
    CHECK(name, !ok && error != NULL && strcmp(error, expected) == 0);
}

static void reject(const char *name, const char *payload, const char *expected)
{
    reject_bytes(name, payload, strlen(payload), expected);
}

void test_telemetry(void)
{
    puts("\n--- Telemetry Tests ---");
    Telemetry data = {0};
    const char *error = "old error";
    CHECK("Valid JSON and field values", telemetry_parse(VALID, strlen(VALID), &data, &error) &&
          strcmp(data.device_id, "sensor_01") == 0 && data.temperature == 24.5 &&
          data.humidity == 56.2 && data.battery == 85 && data.timestamp == 123);
    CHECK("Successful parse clears error", error == NULL);
    CHECK("JSON parse leaves local reception time unset", !data.received_at_valid);
    CHECK("Optional NULL error pointer", telemetry_parse(VALID, strlen(VALID), &data, NULL));
    CHECK("Allowed device ID characters", telemetry_parse(WITH_ID("Az09_-"), strlen(WITH_ID("Az09_-")), &data, NULL));
    reject("Empty device ID", WITH_ID(""), "Invalid device ID");
    reject("Space in device ID", WITH_ID("sensor 01"), "Invalid device ID");
    reject("Slash in device ID", WITH_ID("sensor/01"), "Invalid device ID");
    reject("Special character in device ID", WITH_ID("sensor$01"), "Invalid device ID");
    reject("Newline in device ID", WITH_ID("sensor\\n01"), "Invalid device ID");
    reject("Non-ASCII device ID", WITH_ID("sensor\\u00a3"), "Invalid device ID");
    char id[65], json[256];
    memset(id, 'A', 63); id[63] = '\0';
    snprintf(json, sizeof(json), WITH_ID("%s"), id);
    CHECK("63-character device ID", telemetry_parse(json, strlen(json), &data, NULL) && strlen(data.device_id) == 63);
    id[63] = 'B'; id[64] = '\0';
    snprintf(json, sizeof(json), WITH_ID("%s"), id);
    reject("64-character device ID rejected", json, "Device ID too long");
    reject_bytes("Embedded NUL byte", VALID "\0extra", sizeof(VALID "\0extra")-1, "Payload contains NUL byte");
    reject_bytes("Trailing NUL byte", VALID, sizeof(VALID), "Payload contains NUL byte");
    reject("Escaped NUL in ID", WITH_ID("sensor\\u0000suffix"), "Payload contains escaped NUL");
    char raw[sizeof(VALID)-1]; memcpy(raw, VALID, sizeof(raw));
    CHECK("Payload without terminator", telemetry_parse(raw, sizeof(raw), &data, NULL));
    reject("Empty payload", "", "Invalid payload or output pointer");
    reject_bytes("NULL payload", NULL, 1, "Invalid payload or output pointer");
    reject("Malformed JSON", "{broken", "Invalid JSON syntax");
    reject("Trailing invalid bytes", VALID " garbage", "Unexpected data after JSON");
    CHECK("Trailing JSON whitespace allowed", telemetry_parse(VALID " \n\t", strlen(VALID " \n\t"), &data, NULL));
    reject("Root is not an object", "[]", "JSON root must be an object");
    reject("Missing device ID", "{\"temperature\":24.5,\"humidity\":56.2,\"battery\":85,\"timestamp\":123}", "Missing field: device_id");
    reject("Missing temperature", "{\"device_id\":\"sensor_01\",\"humidity\":50,\"battery\":85,\"timestamp\":123}", "Missing field: temperature");
    reject("Missing humidity", "{\"device_id\":\"sensor_01\",\"temperature\":24,\"battery\":85,\"timestamp\":123}", "Missing field: humidity");
    reject("Missing battery", "{\"device_id\":\"sensor_01\",\"temperature\":24,\"humidity\":50,\"timestamp\":123}", "Missing field: battery");
    reject("Missing timestamp", "{\"device_id\":\"sensor_01\",\"temperature\":24,\"humidity\":50,\"battery\":85}", "Missing field: timestamp");
    reject("Temperature string", FIELDS("\"abc\"","50","85","123"), "Invalid type: temperature");
    reject("Humidity null", FIELDS("24","null","85","123"), "Invalid type: humidity");
    reject("Battery boolean", FIELDS("24","50","true","123"), "Invalid type: battery");
    reject("Timestamp string", FIELDS("24","50","85","\"123\""), "Invalid type: timestamp");
    reject("Non-finite temperature", FIELDS("1e999","50","85","123"), "Temperature out of range");
    reject("Humidity above 100", FIELDS("24","101","85","123"), "Humidity out of range");
    reject("Humidity below zero", FIELDS("24","-1","85","123"), "Humidity out of range");
    reject("Battery above 100", FIELDS("24","50","101","123"), "Battery out of range");
    reject("Battery below zero", FIELDS("24","50","-1","123"), "Battery out of range");
    reject("Negative timestamp", FIELDS("24","50","85","-1"), "Timestamp out of range or not an integer");
    reject("Fractional timestamp", FIELDS("24","50","85","1.5"), "Timestamp out of range or not an integer");
    reject("Timestamp exceeds safe integer range", FIELDS("24","50","85","9007199254740992"), "Timestamp out of range or not an integer");
    CHECK("Percentage and timestamp lower boundaries", telemetry_parse(FIELDS("-5","0","0","0"), strlen(FIELDS("-5","0","0","0")), &data, NULL));
    CHECK("Percentage upper boundaries", telemetry_parse(FIELDS("24","100","100","123"), strlen(FIELDS("24","100","100","123")), &data, NULL));
    data = sample_telemetry();
    CHECK("Invalid parse leaves previous output unchanged", !telemetry_parse("{broken", 7, &data, NULL) &&
          strcmp(data.device_id, "sensor_01") == 0 && data.temperature == 24.5 && data.humidity == 56.2 && data.battery == 85 && data.timestamp == 0);

    puts("\n--- Elapsed Time Tests ---");
    struct timespec now = {.tv_sec = 105, .tv_nsec = 100000000};
    CHECK("Unknown reception time", telemetry_elapsed_seconds(&data, &now) == -1);
    data.received_at_valid = true;
    data.received_at = (struct timespec){.tv_sec = 100, .tv_nsec = 100000000};
    CHECK("Five seconds elapsed", telemetry_elapsed_seconds(&data, &now) == 5);
    data.received_at.tv_nsec = 900000000;
    CHECK("Fractional seconds rounded down", telemetry_elapsed_seconds(&data, &now) == 4);
    now = data.received_at;
    CHECK("Fresh message has zero elapsed seconds", telemetry_elapsed_seconds(&data, &now) == 0);
    now.tv_nsec -= 1;
    CHECK("Earlier clock reading handled", telemetry_elapsed_seconds(&data, &now) == -1);
    now.tv_sec += 10;
    now.tv_nsec = data.received_at.tv_nsec;
    data.timestamp = 9007199254740991LL;
    CHECK("Elapsed time independent of sensor timestamp", telemetry_elapsed_seconds(&data, &now) == 10);
}
