#include "thresholds.h"
#include <cjson/cJSON.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

Thresholds thresholds_defaults(void)
{
    return (Thresholds) {
        .temperature_max = 30.0,
        .humidity_max = 80.0,
        .battery_min = 20.0
    };
}

static double read_threshold(const cJSON *root, const char *name, double default_value, int percentage)
{
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(root, name);

    if (cJSON_IsNumber(item) && isfinite(item->valuedouble))
    {
        double value = item->valuedouble;

        if (!percentage || (value >= 0.0 && value <= 100.0))
        {
            return value;
        }
    }

    fprintf(stderr,"[WARNING] Invalid or missing %s. Using %.1f\n", name, default_value);
    return default_value;
}

Thresholds thresholds_load(const char *filename)
{
    Thresholds thresholds = thresholds_defaults();

    FILE *file = fopen(filename, "rb");

    if (file == NULL)
    {
        fprintf(stderr, "[WARNING] Cannot open %s. Using defaults.\n", filename);
        return thresholds;
    }

    char buffer[4096];
    size_t length = fread(buffer, 1, sizeof(buffer), file);
    int read_error = ferror(file);

    fclose(file);

    if (read_error || length == 0 || length >= sizeof(buffer) || memchr(buffer, '\0', length) != NULL)
    {
        fprintf(stderr, "[WARNING] Invalid config file. Using defaults.\n");
        return thresholds;
    }

    buffer[length] = '\0';

    cJSON *root = cJSON_ParseWithLengthOpts(buffer, length + 1, NULL, 1);

    if (!cJSON_IsObject(root))
    {
        fprintf(stderr, "[WARNING] Invalid JSON. Using defaults.\n");
        cJSON_Delete(root);
        return thresholds;
    }

    thresholds.temperature_max = read_threshold(root, "temperature_max", thresholds.temperature_max, 0);
    thresholds.humidity_max = read_threshold(root, "humidity_max", thresholds.humidity_max, 1);
    thresholds.battery_min = read_threshold(root, "battery_min", thresholds.battery_min, 1);
    cJSON_Delete(root);
    return thresholds;
}
