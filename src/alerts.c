#include "alerts.h"

size_t alerts_check(const Telemetry *data, const Thresholds *thresholds, Alert alerts[MAX_ALERTS])
{
    if (data == NULL || thresholds == NULL || alerts == NULL)
    {
        return 0;
    }

    size_t count = 0;
    if (data->temperature > thresholds->temperature_max)
    {
        alerts[count++] = (Alert){"HIGH_TEMPERATURE", data->temperature};
    }
    if (data->humidity > thresholds->humidity_max)
    {
        alerts[count++] = (Alert){"HIGH_HUMIDITY", data->humidity};
    }
    if (data->battery < thresholds->battery_min)
    {
        alerts[count++] = (Alert){"LOW_BATTERY", data->battery};
    }

    return count;
}
