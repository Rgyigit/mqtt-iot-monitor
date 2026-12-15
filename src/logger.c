#include "logger.h"
#include "display.h"
#include <time.h>

#define MAX_LOG_TOPIC_LENGTH 160

void logger_init(Logger *logger, const char *path)
{
    logger->path = path;
    logger->file = NULL;
}

bool logger_is_enabled(const Logger *logger)
{
    return logger->file != NULL;
}

bool logger_enable(Logger *logger)
{
    if (logger_is_enabled(logger)) return true;
    logger->file = fopen(logger->path, "a");
    if (logger->file == NULL)
    {
        fprintf(stderr, "[ERROR] Cannot open log file: %s\n", logger->path);
        return false;
    }
    return true;
}

void logger_close(Logger *logger)
{
    if (logger->file != NULL) {
        if (fclose(logger->file) == EOF)
        {
            fprintf(stderr, "[ERROR] Cannot close log file cleanly: %s\n", logger->path);
        }
        logger->file = NULL;
    }
}

static void logger_check_write(Logger *logger)
{
    if (fflush(logger->file) == EOF || ferror(logger->file))
    {
        fprintf(stderr, "[ERROR] Log write failed. Logging disabled: %s\n", logger->path);
        logger_close(logger);
    }
}

void logger_telemetry(Logger *logger, const Telemetry *data)
{
    if (!logger_is_enabled(logger)) return;
    display_write_telemetry(logger->file, data);
    logger_check_write(logger);
}

void logger_alert(Logger *logger, const Telemetry *data, const char *alert_name)
{
    if (!logger_is_enabled(logger)) return;
    display_write_alert(logger->file, data, alert_name, false);
    logger_check_write(logger);
}


void logger_rejected(Logger *logger, const char *topic, const char *reason)
{
    if (!logger_is_enabled(logger)) return;

    char timestamp[9] = "--:--:--";
    time_t now = time(NULL);
    struct tm time_info;
    if (now == (time_t)-1 || localtime_r(&now, &time_info) == NULL || strftime(timestamp, sizeof(timestamp), "%H:%M:%S", &time_info) == 0)
    {
        snprintf(timestamp, sizeof(timestamp), "--:--:--");
    }

    if (topic == NULL) topic = "(unknown)";
    if (reason == NULL) reason = "Unknown reason";

    fprintf(logger->file, "[%s] REJECTED: topic=", timestamp);
    size_t i = 0;
    
    for (; i < MAX_LOG_TOPIC_LENGTH && topic[i] != '\0'; ++i)
    {
        unsigned char c = (unsigned char)topic[i];
        fputc(c >= 32 && c <= 126 ? c : '?', logger->file);
    }
    if (topic[i] != '\0') fputs("...", logger->file);
    fprintf(logger->file, " | reason=%s\n", reason);
    logger_check_write(logger);
}
