#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "mqtt_client.h"
#include "display.h"
#include "keyboard.h"

#define KEY_POLL_MS 100

static volatile sig_atomic_t running = 1;

static void signal_handler(int sig)
{
    (void)sig;
    running = 0;
}

static void print_usage(const char *program)
{
    printf("Usage: %s [-H HOST] [-P PORT] [-o FILE] [-h]\n",program);
    printf("  -H HOST  Broker hostname (default: localhost)\n");
    printf("  -P PORT  Broker port (default: 1883)\n");
    printf("  -o FILE  Enable logging to FILE\n");
    printf("  -h       Show help\n");
    printf("\nKeyboard controls:\n");
    printf("  l        Toggle logging\n");
    printf("  d        Show device summary\n");
    printf("  Ctrl+C   Exit\n");
}

static bool parse_port(const char *text, int *port)
{
    if (text == NULL || *text == '\0') return false;
    for (const char *p = text; *p; ++p)
    {
        if (*p < '0' || *p > '9') return false;
    }
    errno = 0;
    char *end = NULL;
    long value = strtol(text, &end, 10);
    if (errno != 0 || *end != '\0' || value < 1 || value > 65535) return false;
    *port = (int)value;
    return true;
}

static void handle_key(int key, Monitor *m)
{
    if (key != 'l' && key != 'L' && key != 'd' && key != 'D')
    {
        return;
    }

    pthread_mutex_lock(&m->mutex);
    switch (key) 
    {
        case 'l':
        case 'L':
            if (logger_is_enabled(&m->logger))
            {
                logger_close(&m->logger);
                puts("[INFO] Logging disabled");
            }
            else if (logger_enable(&m->logger))
            {
                printf("[INFO] Logging enabled: %s\n", m->logger.path);
            }
            break;
        case 'd':
        case 'D':
            display_device_summary(m->manager.devices, m->manager.count);
            break;
        default:
            break;
    }
    fflush(stdout);
    pthread_mutex_unlock(&m->mutex);
}
int main(int argc, char *argv[])
{
    const char *host = "localhost";
    int port = 1883;
    const char *log_path = "monitor.log";
    bool start_logging = false;
    int opt;
    while ((opt = getopt(argc, argv, "H:P:o:h")) != -1)
    {
        switch (opt)
        {
            case 'H':
                if (optarg[0] == '\0' || optarg[0] == '-')
                {
                    fputs("[ERROR] Invalid broker hostname\n", stderr);
                    return EXIT_FAILURE;
                }
                host = optarg;
                break;
            case 'P':
                if (!parse_port(optarg, &port))
                {
                    fputs("[ERROR] Port must be between 1 and 65535\n", stderr);
                    return EXIT_FAILURE;
                }
                break;
            case 'o':
                if (optarg[0] == '\0' || optarg[0] == '-')
                {
                    fputs("[ERROR] -o requires a file path\n", stderr);
                    return EXIT_FAILURE;
                }
                log_path = optarg;
                start_logging = true;
                break;
            case 'h':
                print_usage(argv[0]);
                return EXIT_SUCCESS;
            default:
                print_usage(argv[0]);
                return EXIT_FAILURE;
        }
    }
    if (optind != argc)
    {
        fputs("[ERROR] Unexpected positional argument\n", stderr);
        return EXIT_FAILURE;
    }

    struct sigaction action = {0};
    action.sa_handler = signal_handler;
    if (sigemptyset(&action.sa_mask) == -1 || sigaction(SIGINT, &action, NULL) == -1 || sigaction(SIGTERM, &action, NULL) == -1)
    {
        perror("[ERROR] Cannot register signal handlers");
        return EXIT_FAILURE;
    }

    Monitor monitor = {0};
    if (pthread_mutex_init(&monitor.mutex, NULL) != 0)
    {
        fputs("[ERROR] Cannot initialize mutex\n", stderr);
        return EXIT_FAILURE;
    }
    device_manager_init(&monitor.manager);
    monitor.thresholds = thresholds_load("thresholds.json");
    monitor.use_color = display_enable_color();
    logger_init(&monitor.logger, log_path);
    if (start_logging) (void)logger_enable(&monitor.logger);

    bool interactive = keyboard_is_interactive();
    if (interactive && !keyboard_init())
    {
        fputs("[WARNING] Cannot initialize keyboard; running without keyboard controls\n", stderr);
        interactive = false;
    }
    puts("=== MQTT IoT Monitor ===");
    printf("[INFO] Active alert thresholds\nTemperature max: %.1f C\nHumidity max:    %.1f %%\nBattery min:     %.1f %%\n\n",
           monitor.thresholds.temperature_max, monitor.thresholds.humidity_max,
           monitor.thresholds.battery_min);
    if (logger_is_enabled(&monitor.logger)) printf("[INFO] Logging enabled: %s\n", log_path);
    else puts("[INFO] Logging disabled");
    if (interactive) puts("[L] Toggle logging | [D] Device summary | [Ctrl+C] Exit");
    printf("[INFO] Connecting to %s:%d\n", host, port);
    fflush(stdout);

    sigset_t signals, previous_mask;
    sigemptyset(&signals);
    sigaddset(&signals, SIGINT);
    sigaddset(&signals, SIGTERM);
    struct mosquitto *client = NULL;
    int status = EXIT_SUCCESS;
    if (pthread_sigmask(SIG_BLOCK, &signals, &previous_mask) != 0)
    {
        fputs("[ERROR] Cannot block shutdown signals\n", stderr);
        status = EXIT_FAILURE;
    } 
    else
    {
        if (running)
        {
            client = mqtt_client_start(&monitor, host, port);
            if (client == NULL) status = EXIT_FAILURE;
        }
        if (pthread_sigmask(SIG_SETMASK, &previous_mask, NULL) != 0)
        {
            fputs("[ERROR] Cannot restore signal mask\n", stderr);
            status = EXIT_FAILURE;
        }
    }
    while (client != NULL && running && status == EXIT_SUCCESS)
    {
        pthread_mutex_lock(&monitor.mutex);
        bool failed = monitor.failed;
        pthread_mutex_unlock(&monitor.mutex);
        if(failed)
        {
            status = EXIT_FAILURE;
            break;
        }
        if(interactive)
        {
            int key = keyboard_poll(KEY_POLL_MS);
            if (key == KEYBOARD_CLOSED)
            {
                keyboard_close();
                interactive = false;
            } 
            else if (running && key >= 0)
            {
                handle_key(key, &monitor);
            }
        }
        else
        {
            (void)poll(NULL, 0, KEY_POLL_MS);
        }
    }

    mqtt_client_stop(client);
    if (monitor.failed) status = EXIT_FAILURE;
    puts("\n[INFO] Shutting down...");
    display_device_summary(monitor.manager.devices, monitor.manager.count);
    printf("Total messages: %zu\nValid messages: %zu\nInvalid messages: %zu\nCapacity: %zu\n", monitor.message_count, monitor.valid_count, monitor.invalid_count, monitor.manager.capacity);
    logger_close(&monitor.logger);
    device_manager_free(&monitor.manager);
    keyboard_close();
    pthread_mutex_destroy(&monitor.mutex);
    puts("[INFO] Shutdown complete");
    return status;
}