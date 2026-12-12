#include "mqtt_client.h"
#include "alerts.h"
#include "display.h"
#include "telemetry.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <cjson/cJSON.h>

static bool topic_matches(const char *topic, const char *id)
{
    char expected[128];
    int n = snprintf(expected, sizeof(expected), "iot/devices/%s/telemetry", id);
    return n >= 0 && (size_t)n < sizeof(expected) && topic != NULL && strcmp(topic, expected) == 0;
}


static void publish_alert(struct mosquitto *client, const Telemetry *data, const Alert *alert)
{
    char topic[128];
    int n = snprintf(topic, sizeof(topic), "iot/devices/%s/alert", data->device_id);
    if (n < 0 || (size_t)n >= sizeof(topic))
    {
        fputs("[ERROR] Alert topic too long\n", stderr);
        return;
    }

    cJSON *root = cJSON_CreateObject();
    if(root == NULL ||
        cJSON_AddStringToObject(root, "device_id", data->device_id) == NULL ||
        cJSON_AddStringToObject(root, "alert", alert->type) == NULL ||
        cJSON_AddNumberToObject(root, "value", alert->value) == NULL ||
        cJSON_AddNumberToObject(root, "timestamp", (double)data->timestamp) == NULL) {
        fputs("[ERROR] Cannot construct alert JSON\n", stderr);
        cJSON_Delete(root);
        return;
    }
    char *payload = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    if (payload == NULL)
    {
        fputs("[ERROR] Cannot serialize alert JSON\n", stderr);
        return;
    }
    int rc = mosquitto_publish(client, NULL, topic, (int)strlen(payload), payload, 0, false);
    if (rc != MOSQ_ERR_SUCCESS)
    {
        fprintf(stderr, "[ERROR] Cannot publish alert: %s\n", mosquitto_strerror(rc));
    }
    cJSON_free(payload);
}

static void on_connect(struct mosquitto *client, void *userdata, int rc)
{
    Monitor *m = userdata;
    pthread_mutex_lock(&m->mutex);
    if(rc == 0) 
    {
        puts("[INFO] Connected to MQTT broker");
        int result = mosquitto_subscribe(client, NULL, TELEMETRY_TOPIC, 0);
        if
        (result != MOSQ_ERR_SUCCESS)
        {
            fprintf(stderr, "[ERROR] Subscribe failed: %s\n", mosquitto_strerror(result));
            m->failed = true;
        }
    } 
    else
    {
        fprintf(stderr, "[ERROR] Broker refused connection: %s\n", mosquitto_connack_string(rc));
        m->failed = true;
    }
    fflush(stdout);
    pthread_mutex_unlock(&m->mutex);
}

static void on_subscribe(struct mosquitto *client, void *userdata, int mid, int count, const int *granted_qos)
{
    (void)client;
    (void)mid;
    Monitor *m = userdata;
    pthread_mutex_lock(&m->mutex);
    if(count != 1 || granted_qos == NULL || granted_qos[0] > 2 || granted_qos[0] < 0)
    {
        fputs("[ERROR] Broker rejected telemetry subscription\n", stderr);
        m->failed = true;
    }
    else
    {
        printf("[INFO] Subscribed to %s\n", TELEMETRY_TOPIC);
    }
    fflush(stdout);
    pthread_mutex_unlock(&m->mutex);
}

static void on_disconnect(struct mosquitto *client, void *userdata, int rc)
{
    (void)client;
    Monitor *m = userdata;
    pthread_mutex_lock(&m->mutex);
    if (rc == 0) {
        puts("[INFO] Disconnected from MQTT broker");
    }
    else
    {
        fprintf(stderr, "[WARNING] MQTT connection lost: %s. Reconnecting...\n", mosquitto_strerror(rc));
    }
    fflush(stdout);
    pthread_mutex_unlock(&m->mutex);
}

static void on_message(struct mosquitto *client, void *userdata, const struct mosquitto_message *message)
{
    Monitor *m = userdata;
    struct timespec received_at = {0};
    bool received_at_valid = clock_gettime(CLOCK_MONOTONIC, &received_at) == 0;
    Telemetry data;
    const char *error = NULL;
    bool valid = message != NULL && message->payloadlen > 0 &&
        telemetry_parse(message->payload, (size_t)message->payloadlen, &data, &error);
    if(valid && !topic_matches(message->topic, data.device_id))
    {
        valid = false;
        error = "Device ID does not match telemetry topic";
    }

    pthread_mutex_lock(&m->mutex);
    ++m->message_count;
    if (!valid)
    {
        ++m->invalid_count;
        fprintf(stderr, "[ERROR] Message %zu: %s\n", m->message_count,
                error != NULL ? error : "Invalid or empty payload");
    }
    else
    {
        ++m->valid_count;
        data.received_at = received_at;
        data.received_at_valid = received_at_valid;
        if (!received_at_valid)
        {
            fputs("[WARNING] Cannot record message reception time\n", stderr);
        }
        if (!device_manager_update(&m->manager, &data))
        {
            fprintf(stderr, "[ERROR] Device update failed: %s\n", data.device_id);
        }
        display_telemetry(&data);
        logger_telemetry(&m->logger, &data);
        Alert alerts[MAX_ALERTS];
        size_t count = alerts_check(&data, &m->thresholds, alerts);
        for (size_t i = 0; i < count; ++i)
        {
            display_alert(&data, alerts[i].type, m->use_color);
            logger_alert(&m->logger, &data, alerts[i].type);
            publish_alert(client, &data, &alerts[i]);
        }
    }
    fflush(stdout);
    pthread_mutex_unlock(&m->mutex);
}

struct mosquitto *mqtt_client_start(Monitor *monitor, const char *host, int port)
{
    int rc = mosquitto_lib_init();
    if (rc != MOSQ_ERR_SUCCESS)
    {
        fprintf(stderr, "[ERROR] MQTT library initialization: %s\n", mosquitto_strerror(rc));
        return NULL;
    }
    struct mosquitto *client = mosquitto_new(NULL, true, monitor);
    if (client == NULL)
    {
        fputs("[ERROR] Cannot create MQTT client\n", stderr);
        mosquitto_lib_cleanup();
        return NULL;
    }
    mosquitto_connect_callback_set(client, on_connect);
    mosquitto_disconnect_callback_set(client, on_disconnect);
    mosquitto_subscribe_callback_set(client, on_subscribe);
    mosquitto_message_callback_set(client, on_message);
    rc = mosquitto_reconnect_delay_set(client, 1, 5, true);
    if (rc == MOSQ_ERR_SUCCESS) rc = mosquitto_connect_async(client, host, port, 30);
    if (rc == MOSQ_ERR_SUCCESS) rc = mosquitto_loop_start(client);
    if (rc != MOSQ_ERR_SUCCESS)
    {
        fprintf(stderr, "[ERROR] MQTT startup: %s\n", mosquitto_strerror(rc));
        mosquitto_destroy(client);
        mosquitto_lib_cleanup();
        return NULL;
    }
    return client;
}

void mqtt_client_stop(struct mosquitto *client)
{
    if (client == NULL) return;
    int rc = mosquitto_disconnect(client);
    if (rc != MOSQ_ERR_SUCCESS && rc != MOSQ_ERR_NO_CONN)
    {
        fprintf(stderr, "[WARNING] MQTT disconnect: %s\n", mosquitto_strerror(rc));
    }
    rc = mosquitto_loop_stop(client, false);
    if (rc != MOSQ_ERR_SUCCESS)
    {
        fprintf(stderr, "[WARNING] MQTT loop stop: %s\n", mosquitto_strerror(rc));
    }
    mosquitto_destroy(client);
    mosquitto_lib_cleanup();
}
