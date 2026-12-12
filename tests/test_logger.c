#include "test_common.h"
#include "logger.h"
#include <unistd.h>

static void read_log(const char *path, char *buffer, size_t size)
{
    FILE *f = fopen(path, "rb");
    REQUIRE(f != NULL);
    size_t n = fread(buffer, 1, size-1, f);
    REQUIRE(!ferror(f)); REQUIRE(feof(f));
    buffer[n] = '\0';
    REQUIRE(fclose(f) == 0);
}

void test_logger(void)
{
    puts("\n--- Logger Tests ---");
    char dir[] = "/tmp/iot-logger-XXXXXX";
    REQUIRE(mkdtemp(dir) != NULL);
    char path[128], bad_path[128], buffer[4096], before[4096];
    snprintf(path, sizeof(path), "%s/test.log", dir);
    snprintf(bad_path, sizeof(bad_path), "%s/nonexistent/test.log", dir);
    Logger logger;
    Telemetry d = sample_telemetry();
    logger_init(&logger, path);
    CHECK("Logger starts disabled", !logger_is_enabled(&logger));
    logger_telemetry(&logger, &d);
    logger_alert(&logger, &d, "HIGH_TEMPERATURE");
    CHECK("Disabled logger does not create file", access(path,F_OK) != 0);
    REQUIRE(logger_enable(&logger));
    CHECK("Enable logging", logger_is_enabled(&logger));
    FILE *original = logger.file;
    CHECK("Enabling twice keeps open file", logger_enable(&logger) && logger.file == original);
    logger_telemetry(&logger, &d);
    read_log(path, buffer, sizeof(buffer));
    CHECK("Telemetry logged and flushed", strstr(buffer,"Device: sensor_01") != NULL &&
          strstr(buffer,"Temperature: 24.5 C") != NULL && strstr(buffer,"Humidity:    56.2 %") != NULL &&
          strstr(buffer,"Battery:     85 %") != NULL);
    logger_alert(&logger,&d,"HIGH_TEMPERATURE");
    read_log(path,buffer,sizeof(buffer));
    CHECK("Alert logged", strstr(buffer,"ALERT: sensor_01 - HIGH_TEMPERATURE") != NULL);
    CHECK("No ANSI escape codes in log", strchr(buffer, '\033') == NULL);
    CHECK("Elapsed time not written to log", strstr(buffer, "Last message:") == NULL);
    strcpy(before,buffer);
    logger_close(&logger);
    CHECK("Close disables logging", !logger_is_enabled(&logger));
    strcpy(d.device_id,"sensor_02");
    logger_telemetry(&logger,&d);
    logger_alert(&logger,&d,"LOW_BATTERY");
    read_log(path,buffer,sizeof(buffer));
    CHECK("No new records while disabled", strcmp(before,buffer) == 0);
    REQUIRE(logger_enable(&logger));
    logger_telemetry(&logger,&d);
    logger_close(&logger);
    read_log(path,buffer,sizeof(buffer));
    CHECK("Reopen appends without deleting previous records", strncmp(buffer,before,strlen(before)) == 0 &&
          strstr(buffer + strlen(before),"Device: sensor_02") != NULL);
    logger_close(&logger);
    CHECK("Closing twice is safe", !logger_is_enabled(&logger));
    logger_init(&logger,bad_path);
    CHECK("Invalid log path handled", !logger_enable(&logger) && !logger_is_enabled(&logger));
    logger_close(&logger);
    REQUIRE(unlink(path) == 0); REQUIRE(rmdir(dir) == 0);
}
