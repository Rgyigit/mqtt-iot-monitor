#include "logger.h"
#include "display.h"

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
