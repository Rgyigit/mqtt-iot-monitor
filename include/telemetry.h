#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#define DEVICE_ID_MAX_LENGTH 64

typedef struct {
    char device_id[DEVICE_ID_MAX_LENGTH];
    double temperature;
    double humidity;
    double battery;
    int64_t timestamp;
} Telemetry;

bool telemetry_parse(const char *payload, size_t payload_length, Telemetry *data, const char **error);


#endif
