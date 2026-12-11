#include "telemetry.h"
#include <cjson/cJSON.h>
#include <string.h>
#include <math.h>

bool telemetry_parse(const char *payload, size_t payload_length, Telemetry *data)
{
    if(payload == NULL ||
        data == NULL || 
        payload_length == 0 )
    {   
        return false;
    }


    const char *parse_end = NULL;

    cJSON *root = cJSON_ParseWithLengthOpts(payload, payload_length, &parse_end, 0);

    if (root == NULL)
    {
        return false;
    }
    bool valid = false;

    while (parse_end < payload + payload_length && strchr(" \t\r\n", *parse_end)!= NULL)
    {
        parse_end ++;
    }
    
    if (parse_end != payload + payload_length || !cJSON_IsObject(root))
    {
        goto cleanup;
    }

    cJSON *id  = cJSON_GetObjectItemCaseSensitive(root, "device_id");
    cJSON *temperature  = cJSON_GetObjectItemCaseSensitive(root, "temperature");
    cJSON *humidity  = cJSON_GetObjectItemCaseSensitive(root, "humidity");
    cJSON *battery  = cJSON_GetObjectItemCaseSensitive(root, "battery");
    cJSON *timestamp  = cJSON_GetObjectItemCaseSensitive(root, "timestamp");

     // Validate types
    if (!cJSON_IsString(id) ||
        !cJSON_IsNumber(temperature) ||
        !cJSON_IsNumber(humidity) ||
        !cJSON_IsNumber(battery) ||
        !cJSON_IsNumber(timestamp))
    {
        goto cleanup;
    }
    
    // Validate device ID
    if (id->valuestring == NULL ||
        strlen(id->valuestring) == 0 ||
        strlen(id->valuestring) >= DEVICE_ID_MAX_LENGTH ||
        strpbrk(id->valuestring, "/+#") != NULL)
    {
        goto cleanup;
    }

    // Validate numerical values
    if (!isfinite(temperature->valuedouble) ||
        !isfinite(humidity->valuedouble) ||
        !isfinite(battery->valuedouble) ||
        !isfinite(timestamp->valuedouble))
    {
        goto cleanup;
    }

    // Validate percentage ranges
    if (humidity->valuedouble < 0 ||
        humidity->valuedouble > 100 ||
        battery->valuedouble < 0 ||
        battery->valuedouble > 100)
    {
        goto cleanup;
    }

    // Validate Unix timestamp
    double ts = timestamp->valuedouble;

    if (ts < 0 ||
        ts > 9007199254740991.0 ||
        ts != floor(ts))
    {
        goto cleanup;
    }

    strcpy(data->device_id, id->valuestring);

    data->temperature = temperature->valuedouble;
    data->humidity = humidity->valuedouble;
    data->battery = battery->valuedouble;
    data->timestamp = (int64_t)ts;

    valid = true;

    cleanup:
    cJSON_Delete(root);

    return valid;
}