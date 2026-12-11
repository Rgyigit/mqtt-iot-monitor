#ifndef ALERTS_H
#define ALERTS_H

#include <stddef.h>
#include "telemetry.h"
#include "thresholds.h"

#define MAX_ALERTS 3

typedef struct
{
    const char *type;
    double value;
}Alert;


size_t alerts_check(const Telemetry *data, const Thresholds *thresholds, Alert alerts[MAX_ALERTS]);

#endif
