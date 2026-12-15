#ifndef MQTT_CLIENT_H
#define MQTT_CLIENT_H

#include <stdbool.h>
#include <pthread.h>
#include <mosquitto.h>
#include "device_manager.h"
#include "thresholds.h"
#include "logger.h"

#define TELEMETRY_TOPIC "iot/devices/+/telemetry"

typedef struct {
    DeviceManager manager;
    Thresholds thresholds;
    Logger logger;
    pthread_mutex_t mutex;
    bool use_color;
    bool failed;
    size_t message_count;
    size_t valid_count;
    size_t invalid_count;
} Monitor;

struct mosquitto *mqtt_client_start(Monitor *monitor, const char *host, int port, bool *retryable);
void mqtt_client_stop(struct mosquitto *client);

#endif
