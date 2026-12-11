#include "test_common.h"
#include "thresholds.h"
#include <unistd.h>

static bool matches(Thresholds t, double temperature, double humidity, double battery)
{
    return t.temperature_max == temperature && t.humidity_max == humidity && t.battery_min == battery;
}

static Thresholds load_bytes(const char *text, size_t length)
{
    char path[] = "/tmp/iot-thresholds-XXXXXX";
    int fd = mkstemp(path);
    REQUIRE(fd >= 0);
    FILE *f = fdopen(fd, "wb");
    REQUIRE(f != NULL);
    REQUIRE(fwrite(text, 1, length, f) == length);
    REQUIRE(fclose(f) == 0);
    Thresholds t = thresholds_load(path);
    REQUIRE(unlink(path) == 0);
    return t;
}

static Thresholds load_text(const char *text)
{
    return load_bytes(text, strlen(text));
}

void test_thresholds(void)
{
    puts("\n--- Threshold Tests ---");
    CHECK("Default thresholds", matches(thresholds_defaults(), 30,80,20));
    CHECK("Valid config", matches(load_text("{\"temperature_max\":40,\"humidity_max\":90,\"battery_min\":10}"),40,90,10));
    CHECK("Partial invalid config fallback", matches(load_text("{\"temperature_max\":40,\"humidity_max\":150,\"battery_min\":10}"),40,80,10));
    CHECK("Missing threshold fallback", matches(load_text("{\"temperature_max\":40,\"humidity_max\":90}"),40,90,20));
    CHECK("Wrong threshold type", matches(load_text("{\"temperature_max\":\"hot\",\"humidity_max\":90,\"battery_min\":10}"),30,90,10));
    CHECK("Negative percentage fallback", matches(load_text("{\"temperature_max\":40,\"humidity_max\":90,\"battery_min\":-1}"),40,90,20));
    CHECK("Non-finite threshold fallback", matches(load_text("{\"temperature_max\":1e999,\"humidity_max\":90,\"battery_min\":10}"),30,90,10));
    CHECK("Percentage threshold boundaries", matches(load_text("{\"temperature_max\":-10,\"humidity_max\":100,\"battery_min\":0}"),-10,100,0));
    CHECK("Malformed config", matches(load_text("{broken"),30,80,20));
    CHECK("Non-object config", matches(load_text("[]"),30,80,20));
    CHECK("Empty config", matches(load_text(""),30,80,20));
    CHECK("Config with NUL", matches(load_bytes("{}\0extra",8),30,80,20));
    char large[4096]; memset(large,' ',sizeof(large));
    CHECK("Oversized config", matches(load_bytes(large,sizeof(large)),30,80,20));
    CHECK("Trailing garbage in config", matches(load_text("{} garbage"),30,80,20));
    char path[] = "/tmp/iot-missing-XXXXXX";
    int fd = mkstemp(path);
    REQUIRE(fd >= 0); REQUIRE(close(fd) == 0); REQUIRE(unlink(path) == 0);
    CHECK("Missing config file", matches(thresholds_load(path),30,80,20));
}
