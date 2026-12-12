#include "display.h"
#include <time.h>

#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define COLOR_RED "\033[31m"
#define COLOR_RESET "\033[0m"

bool display_enable_color(void)
{
    const char *term = getenv("TERM");
    return isatty(STDOUT_FILENO) == 1 && term != NULL && term[0] != '\0' && strcmp(term, "dumb") != 0;
}

static void format_timestamp(int64_t timestamp, char buffer[9])
{
    time_t raw_time = (time_t)timestamp;
    if ((int64_t)raw_time != timestamp)
    {
        snprintf(buffer, 9, "--:--:--");
        return;
    }
    struct tm time_info;
    if (localtime_r(&raw_time, &time_info) == NULL || strftime(buffer, 9, "%H:%M:%S", &time_info) == 0)
    {
        snprintf(buffer, 9, "--:--:--");
    }
}

static void write_telemetry_fields(FILE *stream, const Telemetry *data)
{
    char time_buffer[9];
    format_timestamp(data->timestamp, time_buffer);
    fprintf(stream, "[%s] Device: %s\n", time_buffer, data->device_id);
    fprintf(stream, "Temperature: %.1f C\n", data->temperature);
    fprintf(stream, "Humidity:    %.1f %%\n", data->humidity);
    fprintf(stream, "Battery:     %.0f %%\n", data->battery);
}

void display_write_alert(FILE *stream, const Telemetry *data, const char *alert_name, bool use_color)
{
    char time_buffer[9];
    format_timestamp(data->timestamp, time_buffer);
    if (use_color) fputs(COLOR_RED, stream);
    fprintf(stream, "[%s] ALERT: %s - %s", time_buffer, data->device_id, alert_name);
    if (use_color) fputs(COLOR_RESET, stream);
    fputc('\n', stream);
}

void display_write_telemetry(FILE *stream, const Telemetry *data)
{
    write_telemetry_fields(stream, data);
    fputc('\n', stream);
}

void display_alert(const Telemetry *data, const char *alert_name, bool use_color)
{
    display_write_alert(stdout, data, alert_name, use_color);
}

void display_telemetry(const Telemetry *data)
{
    display_write_telemetry(stdout, data);
}

void display_device_summary(const Telemetry *devices, size_t count)
{
    printf("\n=== Device Summary ===\n");
    printf("Total devices: %zu\n\n", count);
    struct timespec now;
    bool clock_ok = clock_gettime(CLOCK_MONOTONIC, &now) == 0;
    for (size_t i = 0; i < count; ++i)
    {
        write_telemetry_fields(stdout, &devices[i]);
        double elapsed = clock_ok ? telemetry_elapsed_seconds(&devices[i], &now) : -1;
        if(elapsed < 0)
        {
            puts("Last message: unknown");
        }
        else
        {
            printf("Last message: %.0f s ago\n", elapsed);
        }
        putchar('\n');
    }
}
