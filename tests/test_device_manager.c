#include "test_common.h"
#include "device_manager.h"

void test_device_manager(void)
{
    puts("\n--- Device Manager Tests ---");
    DeviceManager m;
    device_manager_init(&m);
    CHECK("Device manager initialization", m.count == 0);
    Telemetry d = sample_telemetry();
    d.received_at = (struct timespec){.tv_sec = 100, .tv_nsec = 123};
    d.received_at_valid = true;
    REQUIRE(device_manager_update(&m, &d));
    CHECK("Stores local reception time", m.devices[0].received_at_valid &&
          m.devices[0].received_at.tv_sec == 100 && m.devices[0].received_at.tv_nsec == 123);
    CHECK("Add new device", m.count == 1 &&
          strcmp(m.devices[0].device_id, d.device_id) == 0 &&
          m.devices[0].temperature == d.temperature);
    d.temperature = 26; d.timestamp = 123;
    d.received_at = (struct timespec){.tv_sec = 105, .tv_nsec = 456};
    REQUIRE(device_manager_update(&m, &d));
    CHECK("Update existing device", m.count == 1 &&
          m.devices[0].temperature == 26 && m.devices[0].timestamp == 123);
    CHECK("Update refreshes reception time", m.devices[0].received_at_valid &&
          m.devices[0].received_at.tv_sec == 105 && m.devices[0].received_at.tv_nsec == 456);
    strcpy(d.device_id, "sensor_02");
    REQUIRE(device_manager_update(&m, &d));
    CHECK("Add distinct device", m.count == 2);
    size_t initial_capacity = m.capacity;
    for (size_t i = 3; i <= 5; ++i) {
        snprintf(d.device_id, sizeof(d.device_id), "sensor_%02zu", i);
        REQUIRE(device_manager_update(&m, &d));
    }
    CHECK("Dynamic array growth", m.count == 5 && m.capacity >= 5 &&
          (initial_capacity >= 5 || m.capacity > initial_capacity));
    CHECK("Data survives reallocation", strcmp(m.devices[0].device_id, "sensor_01") == 0 &&
          m.devices[0].temperature == 26);
    for (size_t i = 6; i <= 100; ++i) {
        snprintf(d.device_id, sizeof(d.device_id), "sensor_%02zu", i);
        REQUIRE(device_manager_update(&m, &d));
    }
    CHECK("100 distinct devices", m.count == 100 && m.capacity >= 100);
    CHECK("Reception time survives array growth", m.devices[0].received_at_valid &&
          m.devices[0].received_at.tv_sec == 105 && m.devices[0].received_at.tv_nsec == 456);
    bool intact = true;
    for (size_t i = 0; i < m.count; ++i) {
        char id[64];
        snprintf(id, sizeof(id), "sensor_%02zu", i+1);
        if (strcmp(m.devices[i].device_id, id) != 0) intact = false;
    }
    CHECK("All 100 device IDs preserved", intact && m.count == 100);
    strcpy(d.device_id, "sensor_50"); d.battery = 12;
    REQUIRE(device_manager_update(&m, &d));
    CHECK("Update after array growth", m.count == 100 && m.devices[49].battery == 12);
    device_manager_free(&m);
    device_manager_init(&m);
    CHECK("Manager can be initialized again after cleanup", m.count == 0);
    device_manager_free(&m);
}
