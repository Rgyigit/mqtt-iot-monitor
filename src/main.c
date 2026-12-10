#include <stdio.h>
#include "telemetry.h"
#include "device_manager.h"
#include "alerts.h"

int main(void)
{
    DeviceManager manager;

    device_manager_init(&manager);

    Telemetry device1 = {
        .device_id = "sensor_01",
        .temperature = 24.5,
        .humidity = 56.2,
        .battery = 85,
        .timestamp = 1794301200
    };

    Telemetry device2 = {
        .device_id = "sensor_02",
        .temperature = 31.2,
        .humidity = 82.1,
        .battery = 18,
        .timestamp = 1794301201
    };

    Telemetry device1_updated = {
        .device_id = "sensor_01",
        .temperature = 26.5,
        .humidity = 58.0,
        .battery = 84,
        .timestamp = 1794301202
    };

    if (!device_manager_update(&manager, &device1) ||
        !device_manager_update(&manager, &device2) ||
        !device_manager_update(&manager, &device1_updated))
    {
        fprintf(stderr, "Device update failed.\n");
        return 1;
    }

    printf("Total devices: %zu\n\n", manager.count);

    for (size_t i = 0; i < manager.count; i++)
    {
        printf("Device: %s\n", manager.devices[i].device_id);
        printf("Temperature: %.1f C\n", manager.devices[i].temperature);
        printf("Humidity: %.1f %%\n", manager.devices[i].humidity);
        printf("Battery: %.1f %%\n\n", manager.devices[i].battery);

        Alert alerts[MAX_ALERTS];
        size_t alert_count = alerts_check(&manager.devices[i], alerts);

        for (size_t j = 0; j < alert_count; j++)
        {
            printf("WARNING: %s (%.1f)\n",alerts[j].type,alerts[j].value);
        }
        printf("\n");
    }

    return 0;
}
