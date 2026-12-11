#include "test_common.h"

static unsigned passed, failed;

void test_check(const char *name, bool result)
{
    printf("[%s] %s\n", result ? "PASS" : "FAIL", name);
    if (result) ++passed;
    else ++failed;
}

int main(void)
{
    puts("=== Running Unit Tests ===");
    test_alerts();
    test_device_manager();
    test_telemetry();
    test_thresholds();
    test_logger();
    printf("\nTotal: %u | Passed: %u | Failed: %u\n", passed + failed, passed, failed);
    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
