#ifndef THRESHOLDS_H
#define THRESHOLDS_H

typedef struct {
    double temperature_max;
    double humidity_max;
    double battery_min;
} Thresholds;

Thresholds thresholds_defaults(void);
Thresholds thresholds_load(const char *filename);

#endif
