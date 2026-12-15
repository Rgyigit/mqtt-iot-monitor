#include "telemetry.h"
#include <cjson/cJSON.h>
#include <string.h>
#include <math.h>

#define MAX_SAFE_JSON_INTEGER 9007199254740991.0

static bool parse_fail(const char **error, const char *message)
{
    if (error != NULL)
    {
        *error = message;
    }
    
    return false;
}

static bool is_valid_device_id(const char *id)
{
    if (id == NULL || id[0] == '\0') {
        return false;
    }

    for (size_t i = 0; id[i] != '\0'; i++)
    {
        char c = id[i];

        if (!((c >= 'A' && c <= 'Z') ||
              (c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') ||
              c == '_' || c == '-')) 
        {
            return false;
        }
    }

    return true;
}

static bool contains_escaped_nul(const char *payload, size_t length)
{
    const char pattern[] = "\\u0000";
    const size_t n = sizeof(pattern) - 1;
    if (length < n)
    {
        return false;
    }
    for (size_t i = 0; i <= length - n; ++i) {
        if (memcmp(payload + i, pattern, n) == 0) {
            return true;
        }
    }
    return false;
}

static bool only_json_whitespace(const char *p, const char *end)
{
    for (; p < end; ++p)
    {
        if (*p != ' ' && *p != '\t' && *p != '\r' && *p != '\n')
        {
            return false;
        }
    }
    return true;
}

static const char *validate_fields(const cJSON *root, Telemetry *parsed)
{
    const cJSON *id = cJSON_GetObjectItemCaseSensitive(root, "device_id");
    const cJSON *temperature = cJSON_GetObjectItemCaseSensitive(root, "temperature");
    const cJSON *humidity = cJSON_GetObjectItemCaseSensitive(root, "humidity");
    const cJSON *battery = cJSON_GetObjectItemCaseSensitive(root, "battery");
    const cJSON *timestamp = cJSON_GetObjectItemCaseSensitive(root, "timestamp");

    if (id == NULL) return "Missing field: device_id";
    if (!cJSON_IsString(id) || id->valuestring == NULL) return "Invalid type: device_id";
    if (strlen(id->valuestring) >= sizeof(parsed->device_id)) return "Device ID too long";
    if (!is_valid_device_id(id->valuestring)) return "Invalid device ID";

    if (temperature == NULL) return "Missing field: temperature";
    if (!cJSON_IsNumber(temperature)) return "Invalid type: temperature";
    if (!isfinite(temperature->valuedouble)) return "Temperature out of range";

    if (humidity == NULL) return "Missing field: humidity";
    if (!cJSON_IsNumber(humidity)) return "Invalid type: humidity";
    if (!isfinite(humidity->valuedouble) || humidity->valuedouble < 0.0 || humidity->valuedouble > 100.0) return "Humidity out of range";

    if (battery == NULL) return "Missing field: battery";
    if (!cJSON_IsNumber(battery)) return "Invalid type: battery";
    if (!isfinite(battery->valuedouble) || battery->valuedouble < 0.0 || battery->valuedouble > 100.0) return "Battery out of range";

    if (timestamp == NULL) return "Missing field: timestamp";
    if (!cJSON_IsNumber(timestamp)) return "Invalid type: timestamp";
    double ts = timestamp->valuedouble;
    if (!isfinite(ts) || ts < 0.0 || ts > MAX_SAFE_JSON_INTEGER || trunc(ts) != ts) return "Timestamp out of range or not an integer";

    memcpy(parsed->device_id, id->valuestring, strlen(id->valuestring) + 1);
    parsed->temperature = temperature->valuedouble;
    parsed->humidity = humidity->valuedouble;
    parsed->battery = battery->valuedouble;
    parsed->timestamp = (int64_t)ts;
    return NULL;
}

bool telemetry_parse(const char *payload, size_t payload_length, Telemetry *data, const char **error)
{
    if (error != NULL)
    {
        *error = NULL;
    }
    if (payload == NULL || data == NULL || payload_length == 0)
    {
        return parse_fail(error, "Invalid payload or output pointer");
    }
    if (memchr(payload, '\0', payload_length) != NULL)
    {
        return parse_fail(error, "Payload contains NUL byte");
    }
    if (contains_escaped_nul(payload, payload_length))
    {
        return parse_fail(error, "Payload contains escaped NUL");
    }

    const char *parse_end = NULL;
    cJSON *root = cJSON_ParseWithLengthOpts(payload, payload_length, &parse_end, 0);
    if (root == NULL)
    {
        return parse_fail(error, "Invalid JSON syntax");
    }
    if (parse_end == NULL || !only_json_whitespace(parse_end, payload + payload_length))
    {
        cJSON_Delete(root);
        return parse_fail(error, "Unexpected data after JSON");
    }
    if (!cJSON_IsObject(root))
    {
        cJSON_Delete(root);
        return parse_fail(error, "JSON root must be an object");
    }

    Telemetry parsed = {0};
    const char *reason = validate_fields(root, &parsed);
    cJSON_Delete(root);
    if (reason != NULL)
    {
        return parse_fail(error, reason);
    }

    *data = parsed;
    return true;
}

double telemetry_elapsed_seconds(const Telemetry *data, const struct timespec *now)
{
    if (!data->received_at_valid) return -1;

    double seconds = difftime(now->tv_sec, data->received_at.tv_sec);
    if (now->tv_nsec < data->received_at.tv_nsec) seconds -= 1;
    return seconds >= 0 ? seconds : -1;
}
