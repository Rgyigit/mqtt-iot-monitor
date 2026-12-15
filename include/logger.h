#ifndef LOGGER_H
#define LOGGER_H

#include <stdbool.h>
#include <stdio.h>
#include "telemetry.h"

typedef struct {
    const char *path;
    FILE *file;
} Logger;

void logger_init(Logger *logger, const char *path);
bool logger_enable(Logger *logger);
void logger_close(Logger *logger);
bool logger_is_enabled(const Logger *logger);
void logger_telemetry(Logger *logger, const Telemetry *data);
void logger_alert(Logger *logger, const Telemetry *data, const char *alert_name);
void logger_rejected(Logger *logger, const char *topic, const char *reason);

#endif
