#include <inttypes.h>
#include <stdint.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "telemetry.h"
#include "device_manager.h"
#include "alerts.h"
#include "thresholds.h"
#include "display.h"
#include "logger.h"
#include "keyboard.h"

#define DEMO_INTERVAL_MS 2000u
#define KEY_POLL_MS 50

static volatile sig_atomic_t running = 1;

static void signal_handler(int sig)
{
    (void)sig;
    running = 0;
}

static void print_usage(const char *program)
{
    printf("Usage: %s [-o FILE] [--once] [-h]\n", program);
    printf("  -o FILE  Start logging to FILE\n");
    printf("  --once   Process six demo messages and exit\n");
    printf("  -h       Show help\n");
}

static void handle_key(int key, Logger *logger, const DeviceManager *manager)
{
    switch (key) {
        case 'l':
        case 'L':
            if (logger_is_enabled(logger))
            {
                logger_close(logger);
                puts("[INFO] Logging disabled");
            } 
            else if (logger_enable(logger)) 
            {
                printf("[INFO] Logging enabled: %s\n", logger->path);
            }
            break;
        case 'd':
        case 'D':
            display_device_summary(manager->devices, manager->count);
            break;
        default:
            break;
    }
}

/* Demo generator, removed when MQTT becomes active*/
static bool demo_message(size_t index, char *buffer, size_t capacity)
{
    static const char *formats[] = {
        "{\"device_id\":\"sensor_01\",\"temperature\":24.5,\"humidity\":56.2,\"battery\":85,\"timestamp\":%" PRId64 "}",
        "{\"device_id\":\"sensor_02\",\"temperature\":34.8,\"humidity\":85,\"battery\":15,\"timestamp\":%" PRId64 "}",
        "{\"device_id\":\"sensor_01\",\"temperature\":25.3,\"humidity\":58.1,\"battery\":84,\"timestamp\":%" PRId64 "}",
        "{\"device_id\":\"sensor_03\",\"temperature\":25,\"battery\":90,\"timestamp\":%" PRId64 "}",
        "{\"device_id\":\"sensor/04\",\"temperature\":24,\"humidity\":50,\"battery\":80,\"timestamp\":%" PRId64 "}"
    };
    int written;
    if (index < sizeof(formats) / sizeof(formats[0]))
    {
        time_t now = time(NULL);
        if (now == (time_t)-1) return false;
        written = snprintf(buffer, capacity, formats[index], (int64_t)now);
    } 
    else 
    {
        written = snprintf(buffer, capacity, "%s", "{broken");
    }
    return written >= 0 && (size_t)written < capacity;
}

int main(int argc, char *argv[])
{
    const char *log_path = "monitor.log";
    bool start_logging = false;
    bool once = false;
    for (int i = 1; i < argc; ++i) 
    {
        if (strcmp(argv[i], "-o") == 0 && i + 1 < argc)
        {
            log_path = argv[++i];
            if (log_path[0] == '\0' || log_path[0] == '-')
            {
                fprintf(stderr, "[ERROR] -o requires a file path\n");
                return 1;
            }
            start_logging = true;
        }
        else if (strcmp(argv[i], "--once") == 0)
        {
            once = true;
        }
        else if (strcmp(argv[i], "-h") == 0)
        {
            print_usage(argv[0]);
            return 0;
        }
        else
        {
            fprintf(stderr, "[ERROR] Invalid argument: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }

    struct sigaction action = {0};
    action.sa_handler = signal_handler;
    if (sigemptyset(&action.sa_mask) == -1 || sigaction(SIGINT, &action, NULL) == -1 || sigaction(SIGTERM, &action, NULL) == -1)
    {
        fprintf(stderr, "[ERROR] Cannot register signal handlers\n");
        return 1;
    }

    const bool interactive = keyboard_is_interactive() && !once;
    if (interactive && !keyboard_init())
    {
        fprintf(stderr, "[ERROR] Cannot initialize keyboard\n");
        return 1;
    }
    const bool use_color = display_enable_color();
    DeviceManager manager;
    device_manager_init(&manager);
    Thresholds thresholds = thresholds_load("thresholds.json");
    Logger logger;
    logger_init(&logger, log_path);
    if (start_logging) (void)logger_enable(&logger);

    puts("=== MQTT IoT Monitor (Linux demo) ===");
    printf("[INFO] Active alert thresholds\n");
    printf("Temperature max: %.1f C\n", thresholds.temperature_max);
    printf("Humidity max:    %.1f %%\n", thresholds.humidity_max);
    printf("Battery min:     %.1f %%\n\n", thresholds.battery_min);
    if (logger_is_enabled(&logger))
    {
        printf("[INFO] Logging enabled: %s\n", logger.path);
    }
    else
    {
        puts("[INFO] Logging disabled");
    }
    if (interactive)
    {
        puts("[L] Toggle logging | [D] Device summary | [Ctrl+C] Exit\n");
    }
    else
    {
        puts("[INFO] Single-pass demo mode\n");
    }

    size_t message_count = 0;
    size_t valid_count = 0;
    size_t invalid_count = 0;
    const size_t demo_count = 6;

    while (running && (interactive || message_count < demo_count))
    {
        char payload[256];
        if (!demo_message(message_count % demo_count, payload, sizeof(payload)))
        {
            fprintf(stderr, "[ERROR] Cannot generate demo message\n");
            break;
        }
        ++message_count;

        Telemetry data;
        const char *error = NULL;
        if (!telemetry_parse(payload, strlen(payload), &data, &error))
        {
            fprintf(stderr, "[ERROR] Message %zu: %s\n", message_count,
                    error != NULL ? error : "Invalid telemetry");
            ++invalid_count;
        }
        else
        {
            ++valid_count;
            if (!device_manager_update(&manager, &data))
            {
                fprintf(stderr, "[ERROR] Device update failed: %s\n", data.device_id);
            }
            display_telemetry(&data);
            logger_telemetry(&logger, &data);
            Alert alerts[MAX_ALERTS];
            size_t alert_count = alerts_check(&data, &thresholds, alerts);
            for (size_t j = 0; j < alert_count; ++j)
            {
                display_alert(&data, alerts[j].type, use_color);
                logger_alert(&logger, &data, alerts[j].type);
            }
        }
        fflush(stdout);

        if (interactive && running)
        {
            struct timespec start, now;
            if (clock_gettime(CLOCK_MONOTONIC, &start) == -1)
            {
                perror("[ERROR] Cannot read monotonic clock");
                break;
            }
            int64_t elapsed_ms = 0;
            while (running && elapsed_ms < DEMO_INTERVAL_MS)
            {
                int64_t remaining = DEMO_INTERVAL_MS - elapsed_ms;
                int timeout = remaining < KEY_POLL_MS ? (int)remaining : KEY_POLL_MS;
                int key = keyboard_poll(timeout);
                if (key == KEYBOARD_CLOSED)
                {
                    running = 0;
                    break;
                }
                if (running && key >= 0)
                {
                    handle_key(key, &logger, &manager);
                    fflush(stdout);
                }
                if (clock_gettime(CLOCK_MONOTONIC, &now) == -1)
                {
                    perror("[ERROR] Cannot read monotonic clock");
                    running = 0;
                    break;
                }
                elapsed_ms = (now.tv_sec - start.tv_sec) * INT64_C(1000) + (now.tv_nsec - start.tv_nsec) / INT64_C(1000000);
            }
        }
    }

    keyboard_close();
    puts("\n[INFO] Shutting down...");
    display_device_summary(manager.devices, manager.count);
    printf("Total messages: %zu\n", message_count);
    printf("Valid messages: %zu\n", valid_count);
    printf("Invalid messages: %zu\n", invalid_count);
    printf("Capacity: %zu\n", manager.capacity);

    logger_close(&logger);
    device_manager_free(&manager);
    puts("[INFO] Shutdown complete");
    return 0;
}
