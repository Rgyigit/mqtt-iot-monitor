CC = gcc
CPPFLAGS += -Iinclude -D_POSIX_C_SOURCE=200809L
CFLAGS += -std=gnu11 -Wall -Wextra -Werror
LDLIBS += -lcjson -lm

TARGET = iot_monitor
SOURCES = src/main.c src/device_manager.c src/telemetry.c src/alerts.c \
          src/thresholds.c src/display.c src/logger.c src/keyboard.c
HEADERS = $(wildcard include/*.h)

.PHONY: all clean deps test
all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) $(LDFLAGS) -o $@ $(LDLIBS)

TEST_TARGET = unit_tests
TEST_SOURCES = $(wildcard tests/*.c)
TEST_MODULES = src/alerts.c src/device_manager.c src/telemetry.c \
               src/thresholds.c src/logger.c src/display.c

$(TEST_TARGET): $(TEST_SOURCES) $(TEST_MODULES) $(HEADERS) $(wildcard tests/*.h)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(TEST_SOURCES) $(TEST_MODULES) $(LDFLAGS) -o $@ $(LDLIBS)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

clean:
	rm -f $(TARGET) $(TEST_TARGET)

deps:
	sudo apt-get update
	sudo apt-get install -y build-essential libcjson-dev
