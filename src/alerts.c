#include "alerts.h"

size_t alerts_check(const Telemetry *data, Alert alerts[MAX_ALERTS])
{
    size_t count = 0;

    if(data->temperature > TEMPERATURE_THRESHOLD)
    {
        alerts[count].type = "HIGH_TEMPERATURE";
        alerts[count].value = data->temperature;
        count++;
    }
    
    if(data->humidity > HUMIDITY_THRESHOLD)
    {
        alerts[count].type = "HIGH_HUMIDITY";
        alerts[count].value = data->humidity;
        count++;
    }

    if(data->battery < BATTERY_THRESHOLD)
    {
        alerts[count].type = "LOW_BATTERY";
        alerts[count].value = data->battery;
        count++;
    }

    return count;
}