#ifndef DEVICE_MANAGER_H
#define DEVICE_MANAGER_H

#include <stdbool.h>
#include <stddef.h>
#include "telemetry.h"

#define MAX_DEVICES 100

typedef struct {
    Telemetry devices[MAX_DEVICES];
    size_t count;
} DeviceManager;

void device_manager_init(DeviceManager *manager);

bool device_manager_update(DeviceManager *manager,
                           const Telemetry *data);

#endif
