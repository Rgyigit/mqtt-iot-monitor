#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <stdint.h>

#define DEVICE_ID_MAX_LENGTH 64

typedef struct {
    char device_id[DEVICE_ID_MAX_LENGTH];
    double temperature;
    double humidity;
    double battery;
    int64_t timestamp;
} Telemetry;

#endif
