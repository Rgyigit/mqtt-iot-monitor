#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <time.h>

#define DEVICE_ID_MAX_LENGTH 64

typedef struct {
    char device_id[DEVICE_ID_MAX_LENGTH];
    double temperature;
    double humidity;
    double battery;
    int64_t timestamp;
    struct timespec received_at; 
    bool received_at_valid;
} Telemetry;


bool telemetry_parse(const char *payload, size_t payload_length,Telemetry *data, const char **error);

double telemetry_elapsed_seconds(const Telemetry *data, const struct timespec *now);



#endif
