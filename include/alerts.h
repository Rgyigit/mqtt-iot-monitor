#ifndef ALERTS_H
#define ALERTS_H

#include <stddef.h>
#include "telemetry.h"

#define MAX_ALERTS 3

#define TEMPERATURE_THRESHOLD 30.0
#define HUMIDITY_THRESHOLD 80.0
#define BATTERY_THRESHOLD 20.0

typedef struct
{
    const char *type;
    double value;
}Alert;


size_t alerts_check(const Telemetry *data, Alert alerts[MAX_ALERTS]);

#endif
