#include "device_manager.h"
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

void device_manager_init(DeviceManager *manager)
{
    manager->devices = NULL;
    manager->count = 0;
    manager->capacity = 0;
}

bool device_manager_update(DeviceManager *manager, const Telemetry *data)
{

    for (size_t i = 0; i < manager->count; i++)
    {
        if (strcmp(manager->devices[i].device_id, data->device_id) == 0)
        {
            manager->devices[i] = *data;
            return true;
        }
    }

    if (manager->count == manager->capacity)
    {

        if (manager->capacity > SIZE_MAX / 2)
        {
            return false;
        }

        size_t new_capacity;

        if (manager->capacity == 0)
        {
            new_capacity = INITIAL_CAPACITY;
        }
        else
        {
            new_capacity = manager->capacity * 2;
        }

        if (new_capacity > SIZE_MAX / sizeof(Telemetry))
        {
            return false;
        }

        Telemetry *temp = realloc(manager->devices, new_capacity * sizeof(Telemetry));

        if (temp == NULL)
        {
            return false;
        }

        manager->devices = temp;
        manager->capacity = new_capacity;
    }

    manager->devices[manager->count] = *data;
    manager->count++;

    return true;
}

void device_manager_free(DeviceManager *manager)
{
    free(manager->devices);

    manager->devices = NULL;
    manager->count = 0;
    manager->capacity = 0;
}
