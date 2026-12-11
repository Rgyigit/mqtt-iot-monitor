
#ifndef DEVICE_MANAGER_H
#define DEVICE_MANAGER_H

#include <stdbool.h>
#include <stddef.h>
#include "telemetry.h"

#define INITIAL_CAPACITY 4

typedef struct {
    Telemetry *devices;
    size_t count;
    size_t capacity;
} DeviceManager;

void device_manager_init(DeviceManager *manager);

bool device_manager_update(DeviceManager *manager, const Telemetry *data);

void device_manager_free(DeviceManager *manager);

#endif
