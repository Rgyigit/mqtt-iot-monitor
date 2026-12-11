#ifndef TEST_COMMON_H
#define TEST_COMMON_H
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "telemetry.h"

void test_check(const char *name, bool passed);
#define CHECK(name, expression) test_check((name), (expression))

#define REQUIRE(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "Test setup failed: %s (%s:%d)\n", \
                #expression, __FILE__, __LINE__); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

static inline Telemetry sample_telemetry(void)
{
    return (Telemetry){.device_id="sensor_01", .temperature=24.5, .humidity=56.2, .battery=85, .timestamp=0};
}

void test_alerts(void);
void test_device_manager(void);
void test_telemetry(void);
void test_thresholds(void);
void test_logger(void);
#endif
