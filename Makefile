CC = gcc
CPPFLAGS += -Iinclude -D_POSIX_C_SOURCE=200809L
CFLAGS += -std=gnu11 -Wall -Wextra -Werror
LDLIBS += -lcjson -lm

TARGET = iot_monitor
SOURCES = src/main.c src/device_manager.c src/telemetry.c src/alerts.c \
          src/thresholds.c src/display.c src/logger.c src/keyboard.c
HEADERS = $(wildcard include/*.h)

.PHONY: all clean deps
all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) $(LDFLAGS) -o $@ $(LDLIBS)

clean:
	rm -f $(TARGET)

deps:
	sudo apt-get update
	sudo apt-get install -y build-essential libcjson-dev
