#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "device_manager.h"

static void test_initialization(void)
{
    DeviceManager manager;

    device_manager_init(&manager);

    assert(manager.devices == NULL);
    assert(manager.count == 0);
    assert(manager.capacity == 0);

    device_manager_free(&manager);

    printf("[PASS] Device manager initialization\n");
}

static void test_add_device(void)
{
    DeviceManager manager;
    device_manager_init(&manager);

    Telemetry data = {
        .device_id = "sensor_01",
        .temperature = 25.0,
        .humidity = 60.0,
        .battery = 85.0,
        .timestamp = 1794301200
    };

    bool result = device_manager_update(&manager, &data);

    assert(result);
    assert(manager.count == 1);
    assert(manager.capacity == 4);
    assert(strcmp(manager.devices[0].device_id, "sensor_01") == 0);
    assert(manager.devices[0].temperature == 25.0);

    device_manager_free(&manager);

    printf("[PASS] Add new device\n");
}

static void test_update_device(void)
{
    DeviceManager manager;
    device_manager_init(&manager);

    Telemetry data = {
        .device_id = "sensor_01",
        .temperature = 25.0,
        .humidity = 60.0,
        .battery = 85.0,
        .timestamp = 1794301200
    };

    bool result = device_manager_update(&manager, &data);
    assert(result);

    data.temperature = 35.0;
    data.humidity = 75.0;
    data.battery = 70.0;
    data.timestamp = 1794301201;

    result = device_manager_update(&manager, &data);

    assert(result);
    assert(manager.count == 1);
    assert(manager.capacity == 4);
    assert(manager.devices[0].temperature == 35.0);
    assert(manager.devices[0].humidity == 75.0);
    assert(manager.devices[0].battery == 70.0);
    assert(manager.devices[0].timestamp == 1794301201);

    device_manager_free(&manager);

    printf("[PASS] Update existing device\n");
}

static void test_capacity_growth(void)
{
    DeviceManager manager;
    device_manager_init(&manager);

    for (int i = 1; i <= 16; i++)
    {
        Telemetry data = {
            .temperature = 25.0,
            .humidity = 60.0,
            .battery = 85.0,
            .timestamp = 1794301200
        };

        snprintf(data.device_id, sizeof(data.device_id), "sensor_%02d", i);

        bool result = device_manager_update(&manager, &data);

        assert(result);
        assert(manager.count == (size_t)i);

        if (i <= 4)
        {
            assert(manager.capacity == 4);
        }
        else if (i <= 8)
        {
            assert(manager.capacity == 8);
        }
        else
        {
            assert(manager.capacity == 16);
        }
    }

    device_manager_free(&manager);

    printf("[PASS] Dynamic capacity growth (4 -> 8 -> 16)\n");
}

static void test_data_preservation(void)
{
    DeviceManager manager;
    device_manager_init(&manager);

    for (int i = 1; i <= 20; i++)
    {
        Telemetry data = {
            .temperature = 20.0 + i,
            .humidity = 60.0,
            .battery = 85.0,
            .timestamp = 1794301200 + i
        };

        snprintf(data.device_id, sizeof(data.device_id), "sensor_%02d", i);

        bool result = device_manager_update(&manager, &data);

        assert(result);
    }

    assert(manager.count == 20);
    assert(manager.capacity == 32);

    for (int i = 1; i <= 20; i++)
    {
        char expected_id[DEVICE_ID_MAX_LENGTH];

        snprintf(expected_id, sizeof(expected_id), "sensor_%02d", i);

        assert(strcmp(manager.devices[i - 1].device_id, expected_id) == 0);

        assert(manager.devices[i - 1].temperature == 20.0 + i);
        assert(manager.devices[i - 1].timestamp == 1794301200 + i);
    }

    device_manager_free(&manager);

    printf("[PASS] Data preservation after reallocation\n");
}

static void test_large_device_count(void)
{
    DeviceManager manager;
    device_manager_init(&manager);

    for (int i = 1; i <= 100; i++)
    {
        Telemetry data = {
            .temperature = 25.0,
            .humidity = 60.0,
            .battery = 85.0,
            .timestamp = 1794301200
        };

        snprintf(data.device_id, sizeof(data.device_id), "sensor_%03d", i);

        bool result = device_manager_update(&manager, &data);

        assert(result);
    }

    assert(manager.count == 100);
    assert(manager.capacity == 128);

    device_manager_free(&manager);

    printf("[PASS] Large device count (100 devices)\n");
}

static void test_cleanup(void)
{
    DeviceManager manager;
    device_manager_init(&manager);

    Telemetry data = {
        .device_id = "sensor_01",
        .temperature = 25.0,
        .humidity = 60.0,
        .battery = 85.0
    };

    bool result = device_manager_update(&manager, &data);
    assert(result);

    device_manager_free(&manager);

    assert(manager.devices == NULL);
    assert(manager.count == 0);
    assert(manager.capacity == 0);

    printf("[PASS] Device manager cleanup\n");
}

static void test_repeated_cleanup(void)
{
    DeviceManager manager;
    device_manager_init(&manager);

    device_manager_free(&manager);
    device_manager_free(&manager);

    assert(manager.devices == NULL);
    assert(manager.count == 0);
    assert(manager.capacity == 0);

    printf("[PASS] Repeated cleanup\n");
}

void run_device_manager_tests(void)
{
    printf("\n--- Device Manager Tests ---\n");

    test_initialization();
    test_add_device();
    test_update_device();
    test_capacity_growth();
    test_data_preservation();
    test_large_device_count();
    test_cleanup();
    test_repeated_cleanup();
}
