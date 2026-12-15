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
    logger_rejected(&logger, "iot/devices/test/telemetry", "Invalid JSON syntax");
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
    logger_rejected(&logger, "iot/devices/test/telemetry", "Invalid JSON syntax");
    read_log(path, buffer, sizeof(buffer));
    CHECK("Rejected message topic and reason logged", strstr(buffer,
          "REJECTED: topic=iot/devices/test/telemetry | reason=Invalid JSON syntax\n") != NULL);
    logger_rejected(&logger, "bad\n\t\033\177\200topic", "Invalid topic");
    read_log(path, buffer, sizeof(buffer));
    CHECK("Rejected topic control and non-ASCII bytes sanitized", strstr(buffer,
          "REJECTED: topic=bad?????topic | reason=Invalid topic\n") != NULL);
    char long_topic[256];
    memset(long_topic, 'x', sizeof(long_topic) - 1);
    long_topic[sizeof(long_topic) - 1] = '\0';
    logger_rejected(&logger, long_topic, "Invalid topic");
    read_log(path, buffer, sizeof(buffer));
    char expected_topic[164];
    memset(expected_topic, 'x', 160);
    strcpy(expected_topic + 160, "...");
    char expected_line[256];
    snprintf(expected_line, sizeof(expected_line), "REJECTED: topic=%s | reason=Invalid topic\n", expected_topic);
    CHECK("Long rejected topic truncated", strstr(buffer, expected_line) != NULL);
    logger_rejected(&logger, NULL, NULL);
    read_log(path, buffer, sizeof(buffer));
    CHECK("Missing rejected topic and reason handled", strstr(buffer,
          "REJECTED: topic=(unknown) | reason=Unknown reason\n") != NULL);
    const char *entry = strstr(buffer, "] REJECTED: topic=");
    CHECK("Rejected records contain time", entry != NULL && entry - buffer >= 9 &&
          entry[-9] == '[' && entry[-6] == ':' && entry[-3] == ':');
    CHECK("No ANSI escape codes in log", strchr(buffer, '\033') == NULL);
    CHECK("Elapsed time not written to log", strstr(buffer, "Last message:") == NULL);
    strcpy(before,buffer);
    logger_close(&logger);
    CHECK("Close disables logging", !logger_is_enabled(&logger));
    strcpy(d.device_id,"sensor_02");
    logger_telemetry(&logger,&d);
    logger_alert(&logger,&d,"LOW_BATTERY");
    logger_rejected(&logger, "iot/devices/test/telemetry", "Invalid JSON syntax");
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
