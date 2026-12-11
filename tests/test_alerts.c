#include "test_common.h"
#include "alerts.h"

static bool one_alert(Telemetry data, Thresholds thresholds,
                      const char *type, double value)
{
    Alert alerts[MAX_ALERTS];
    return alerts_check(&data, &thresholds, alerts) == 1 &&
           strcmp(alerts[0].type, type) == 0 && alerts[0].value == value;
}

void test_alerts(void)
{
    puts("\n--- Alert Tests ---");
    Thresholds t = thresholds_defaults();
    Telemetry d = sample_telemetry();
    Alert a[MAX_ALERTS];
    CHECK("No alert", alerts_check(&d, &t, a) == 0);
    d.temperature = 35;
    CHECK("High temperature", one_alert(d, t, "HIGH_TEMPERATURE", 35));
    d = sample_telemetry(); d.humidity = 85;
    CHECK("High humidity", one_alert(d, t, "HIGH_HUMIDITY", 85));
    d = sample_telemetry(); d.battery = 15;
    CHECK("Low battery", one_alert(d, t, "LOW_BATTERY", 15));
    d.temperature = 35; d.humidity = 85;
    CHECK("Multiple alerts", alerts_check(&d, &t, a) == 3 &&
          strcmp(a[0].type, "HIGH_TEMPERATURE") == 0 &&
          strcmp(a[1].type, "HIGH_HUMIDITY") == 0 &&
          strcmp(a[2].type, "LOW_BATTERY") == 0);
    d.temperature = 30; d.humidity = 80; d.battery = 20;
    CHECK("Exact threshold boundaries", alerts_check(&d, &t, a) == 0);
    d.temperature = 29.99; d.humidity = 79.99; d.battery = 20.01;
    CHECK("Near thresholds - safe values", alerts_check(&d, &t, a) == 0);
    d.temperature = 30.01; d.humidity = 80.01; d.battery = 19.99;
    CHECK("Near thresholds - unsafe values", alerts_check(&d, &t, a) == 3);
    t = (Thresholds){40, 90, 10};
    d.temperature = 34.8; d.humidity = 85; d.battery = 15;
    CHECK("Custom thresholds suppress alerts", alerts_check(&d, &t, a) == 0);
    d.temperature = 41;
    CHECK("Custom temperature threshold", one_alert(d, t, "HIGH_TEMPERATURE", 41));
    d.temperature = 40; d.humidity = 91;
    CHECK("Custom humidity threshold", one_alert(d, t, "HIGH_HUMIDITY", 91));
    d.humidity = 90; d.battery = 9;
    CHECK("Custom battery threshold", one_alert(d, t, "LOW_BATTERY", 9));
    d.battery = 10;
    CHECK("Custom threshold boundaries", alerts_check(&d, &t, a) == 0);
}
