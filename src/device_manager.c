#include "device_manager.h"
#include <string.h>

void device_manager_init(DeviceManager *manager)
{
    manager->count = 0;
}

bool device_manager_update(DeviceManager *manager,
                           const Telemetry *data)
{
    for (size_t i = 0; i < manager->count; i++)
    {
        if (strcmp(manager->devices[i].device_id,
                   data->device_id) == 0)
        {
            manager->devices[i] = *data;
            return true;
        }
    }

    if (manager->count >= MAX_DEVICES)
    {
        return false;
    }

    manager->devices[manager->count] = *data;
    manager->count++;

    return true;
}
