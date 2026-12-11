#include <stdio.h>

void run_alert_tests(void);
void run_device_manager_tests(void);
void run_telemetry_tests(void);

int main(void)
{
    printf("=== Running Unit Tests ===\n");

    run_alert_tests();
    run_device_manager_tests();
    run_telemetry_tests();

    printf("\nAll unit tests passed.\n");

    return 0;
}
