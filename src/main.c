#include <stdio.h>
#include <string.h>
#include "telemetry.h"
#include "device_manager.h"
#include "alerts.h"

int main(void)
{
    DeviceManager manager;
    device_manager_init(&manager);

    const char *messages[] = {
        "{\"device_id\":\"sensor_01\","
        "\"temperature\":24.5,"
        "\"humidity\":56.2,"
        "\"battery\":85,"
        "\"timestamp\":1794301200}",

        "{\"device_id\":\"sensor_02\","
        "\"temperature\":31.2,"
        "\"humidity\":82.1,"
        "\"battery\":18,"
        "\"timestamp\":1794301201}",

        "{\"device_id\":\"sensor_01\","
        "\"temperature\":26.5,"
        "\"humidity\":58.0,"
        "\"battery\":84,"
        "\"timestamp\":1794301202}",

        "{\"device_id\":\"sensor_03\","
        "\"temperature\":25.0,"
        "\"humidity\":150,"
        "\"battery\":70,"
        "\"timestamp\":1794301203}",

        "{\"device_id\":\"sensor_04\"}",

        "{invalid json}"
    };

    size_t message_count =
        sizeof(messages) / sizeof(messages[0]);

    for (size_t i = 0; i < message_count; i++)
    {
        Telemetry data;

        printf("\n--- Message %zu ---\n", i + 1);

        if (!telemetry_parse(messages[i],
                             strlen(messages[i]),
                             &data))
        {
            fprintf(stderr, "Invalid telemetry message.\n");
            continue;
        }

        if (!device_manager_update(&manager, &data))
        {
            fprintf(stderr, "Device update failed.\n");
            continue;
        }

        printf("Device: %s\n", data.device_id);
        printf("Temperature: %.1f C\n", data.temperature);
        printf("Humidity: %.1f %%\n", data.humidity);
        printf("Battery: %.1f %%\n", data.battery);

        Alert alerts[MAX_ALERTS];

        size_t alert_count = alerts_check(&data, alerts);

        for (size_t j = 0; j < alert_count; j++)
        {
            printf("WARNING: %s (%.1f)\n",
                   alerts[j].type,
                   alerts[j].value);
        }
    }

    printf("\nTotal devices: %zu\n", manager.count);
    printf("Device capacity: %zu\n", manager.capacity);



printf("\n--- Dynamic Array Test ---\n");

for (int i = 3; i <= 100; i++)
{
    Telemetry test = {
        .temperature = 25.0,
        .humidity = 60.0,
        .battery = 85.0,
        .timestamp = 1794301200
    };

    snprintf(test.device_id, sizeof(test.device_id), "sensor_%02d", i);

    bool result = device_manager_update(&manager, &test);

    printf("%s | Count: %zu | Capacity: %zu | %s\n",
           test.device_id,
           manager.count,
           manager.capacity,
           result ? "Added" : "Rejected");
}

    device_manager_free(&manager);


    return 0;
}
