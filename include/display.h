#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include "telemetry.h"

bool display_enable_color(void);

void display_write_telemetry(FILE *stream, const Telemetry *data);
void display_write_alert(FILE *stream, const Telemetry *data, const char *alert_name, bool use_color);

void display_telemetry(const Telemetry *data);
void display_alert(const Telemetry *data, const char *alert_name, bool use_color);
void display_device_summary(const Telemetry *devices, size_t count);

#endif
