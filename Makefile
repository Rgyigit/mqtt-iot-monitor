CC = gcc
CPPFLAGS += -Iinclude -D_POSIX_C_SOURCE=200809L
CFLAGS += -std=gnu11 -Wall -Wextra -Werror -pthread
LDLIBS += -lcjson -lm -pthread
MQTT_LIBS = -lmosquitto

TARGET = iot_monitor
SOURCES = src/main.c src/device_manager.c src/telemetry.c src/alerts.c \
          src/thresholds.c src/display.c src/logger.c src/keyboard.c src/mqtt_client.c
HEADERS = $(wildcard include/*.h)

.PHONY: all clean deps test simulator-deps simulator
all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) $(LDFLAGS) -o $@ $(LDLIBS) $(MQTT_LIBS)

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
	sudo apt-get install -y build-essential libcjson-dev libmosquitto-dev mosquitto mosquitto-clients python3 python3-venv

simulator-deps:
	python3 -m venv .venv
	.venv/bin/python -m pip install -r requirements.txt

simulator:
	.venv/bin/python mqtt_simulator.py
