# MQTT IoT Device Monitor

## 1. Overview

A command-line application written in C for monitoring multiple IoT devices over MQTT on Linux. It receives JSON telemetry, validates incoming messages and stores the latest information for each device. When a measurement violates an alert threshold the application displays a warning and publishes an MQTT alert. It also supports file logging, device summaries, configurable thresholds and automatic reconnection.

### System architecture

```mermaid
flowchart LR
    A[Python simulator] -->|Telemetry| B[Mosquitto broker]
    B -->|Telemetry| C[C IoT monitor]
    C -->|Alerts| B
    C --> D[Terminal]
    C --> E[Log file]
```


## 2. Dependencies

The project targets Ubuntu/Linux and uses the following dependencies:

| Dependency | Purpose |
| --- | --- |
| GCC and Make | Building the C application |
| `libmosquitto-dev` | MQTT client library |
| `libcjson-dev` | JSON parsing and serialization |
| `mosquitto` | Local MQTT broker |
| `mosquitto-clients` | MQTT publishing and subscription tools |
| `python3`, `python3-venv` | Running the simulator |
| `paho-mqtt` 2.x | Python MQTT client library |

From the repository root, install the system dependencies with:

```bash
make deps
```

If Make is not installed yet, run `sudo apt update && sudo apt install -y make` first. The `deps` target uses the APT package manager. Python dependencies are installed separately using `make simulator-deps`.

## 3. Build

Run the following commands from the repository root:

```bash
make          # Build the monitor
make test     # Build and run the unit tests
make clean    # Remove the executables
```

The generated application is `iot_monitor`. The Makefile uses GNU C11 (`-std=gnu11`) and compiles with `-Wall -Wextra -Werror`.

### Project structure

```text
src/                  C implementation files
include/              C header files
tests/                Unit tests and MQTT smoke test
.github/workflows/    GitHub Actions workflow
Makefile              Build and dependency targets
thresholds.json       Alert threshold configuration
mqtt_simulator.py     Python telemetry simulator
requirements.txt      Python dependencies
```

## 4. Usage

Start the monitor with the default broker settings:

```bash
./iot_monitor
```

### Command-line arguments

| Argument | Description | Default |
| --- | --- | --- |
| `-H HOST` | MQTT broker hostname or IP address | `localhost` |
| `-P PORT` | MQTT broker port | `1883` |
| `-o FILE` | Enable logging at startup and specify the log file | Logging disabled; `monitor.log` when enabled interactively |
| `-h` | Display help and exit | — |

Examples:

```bash
./iot_monitor -H localhost -P 1883
./iot_monitor -H localhost -P 1883 -o monitor.log
./iot_monitor -h
```

### Keyboard controls

| Key | Action |
| --- | --- |
| `l` / `L` | Toggle file logging |
| `d` / `D` | Display all known devices and the time elapsed since their last received message |
| `Ctrl+C` | Stop the monitor and release resources |


### Alert thresholds

The application reads `thresholds.json` from its current working directory at startup:

```json
{
    "temperature_max": 30,
    "humidity_max": 80,
    "battery_min": 20
}
```

| Alert | Default condition |
| --- | --- |
| `HIGH_TEMPERATURE` | Temperature > 30 °C |
| `HIGH_HUMIDITY` | Humidity > 80% |
| `LOW_BATTERY` | Battery < 20% |

Multiple alerts can be generated from one message. Values equal to the thresholds do not trigger alerts. Missing or invalid configuration values fall back to their defaults with a warning. Restart the monitor after changing the configuration.

## 5. MQTT Topics and Messages

### Telemetry

Subscription: `iot/devices/+/telemetry`

Example topic: `iot/devices/sensor_01/telemetry`

```json
{
    "device_id": "sensor_01",
    "temperature": 24.5,
    "humidity": 56.2,
    "battery": 85,
    "timestamp": 1794301200
}
```

All five fields are required. The temperature must be a finite number, humidity and battery must be between 0 and 100, and the timestamp must be a non-negative integer. Invalid messages are rejected without updating device data or generating sensor alerts. When logging is enabled, rejected messages are recorded with a local timestamp and the reason for rejection.

### Alerts

Publish topic: `iot/devices/<device_id>/alert`

Example topic: `iot/devices/sensor_01/alert`

```json
{
    "device_id": "sensor_01",
    "alert": "LOW_BATTERY",
    "value": 15,
    "timestamp": 1794301200
}
```

Each alert contains the triggering value and the timestamp from the corresponding telemetry message. Telemetry subscriptions and alert publications use MQTT QoS 0.

## 6. Linux Setup

Clone or download this repository and open a terminal in its root directory. Install the dependencies, build the monitor and prepare the Python environment:

```bash
make deps
make
make simulator-deps
```

Start the Mosquitto service:

```bash
sudo systemctl start mosquitto
```


**Terminal 1 — Monitor:**

```bash
./iot_monitor -o monitor.log
```

**Terminal 2 — Simulator:**

```bash
make simulator
```

The simulator uses `localhost:1883` by default. To use a remote broker, change its `BROKER` and `PORT` settings and pass the corresponding `-H` and `-P` arguments to the monitor. Stop the monitor and simulator with Ctrl+C.


## 7. Testing

### Unit tests

```bash
make test
```

The tests cover telemetry validation, dynamic device management, alert thresholds, configuration loading, file logging (including rejected messages) and elapsed-time calculation.

**Reported result:** 108/108 checks passed.

### MQTT integration test

Start Mosquitto and stop any running simulator or other telemetry publishers/monitors. Ensure `thresholds.json` contains the default thresholds before running the smoke test:

```bash
sudo systemctl start mosquitto
make
bash tests/mqtt_smoke.sh
```

The script starts its own monitor and alert subscriber, publishes two valid and two invalid messages and verifies all three alert types, their JSON fields, rejected-message logging, message counters, device summaries and shutdown.

**Reported result:** MQTT smoke test passed.

### Assignment test results

The following scenarios were successfully tested during development.

| # | Test scenario | Result |
| --- | --- | --- |
| 1 | Connect to the MQTT broker | PASS — Connected and subscribed to the telemetry. |
| 2 | Receive telemetry from multiple devices | PASS — Data received from three simulated sensors. |
| 3 | Parse and display JSON messages | PASS — Valid telemetry displayed with device IDs and timestamps. |
| 4 | Detect high temperature | PASS — `HIGH_TEMPERATURE` displayed above 30 °C. |
| 5 | Detect high humidity | PASS — `HIGH_HUMIDITY` displayed above 80%. |
| 6 | Detect low battery | PASS — `LOW_BATTERY` displayed below 20%. |
| 7 | Publish MQTT alerts | PASS — Alert topics and JSON fields verified by the smoke test. |
| 8 | Handle malformed JSON | PASS — Invalid payloads rejected and logged without stopping the monitor. |
| 9 | Handle disconnection and reconnection | PASS — The monitor resumed receiving telemetry after the broker restarted. |
| 10 | Graceful Ctrl+C shutdown | PASS — The monitor completed its shutdown and returned control to the terminal. |

Additional manual tests passed for startup with the broker unavailable, recovery when the broker started and Ctrl+C during startup retries.

### Manual MQTT verification

With the broker and monitor running, publish an invalid payload to verify rejection (start the monitor with `-o monitor.log` to check the file):

```bash
mosquitto_pub -h localhost -t 'iot/devices/sensor_01/telemetry' -m '{broken'
```

To verify reconnection, stop and start the broker while the monitor is running:

```bash
sudo systemctl stop mosquitto
sudo systemctl start mosquitto
```

The monitor should reconnect, subscribe again and resume receiving telemetry when the simulator is publishing. The same startup recovery can be checked by starting the monitor while the broker is stopped then starting the broker in another terminal.

### Continuous integration

The `Unit Tests` GitHub Actions workflow is triggered manually using **Actions → Unit Tests → Run workflow**. It installs dependencies on Ubuntu, builds the application, runs unit tests, starts Mosquitto and runs the MQTT smoke test.

### Demo

![MQTT IoT Device Monitor demo](docs/demo.gif)

## 8. Known Limitations

- The application targets Linux and is not designed for Windows execution. Cross-platform support is not implemented.
- MQTT QoS 0 is used, so message delivery is not guaranteed. Messages missed during disconnection are not recovered by the monitor.
- TLS and MQTT authentication options are not implemented. The intended setup is a local or trusted test network.
- Device information is kept in memory and is lost when the monitor exits. Device lookup uses a linear search and the device list grows dynamically without a configured maximum.
- Offline devices are not removed or automatically flagged. The device summary displays elapsed time since the last received message instead.
- Alerts are generated for each incoming message that violates the threshold; alert deduplication and hysteresis are not implemented.
- Threshold settings are loaded once from the current working directory. Changes require restarting the monitor.
- JSON parsing uses cJSON, with additional application-level validation rather than a separate strict JSON validator.

### Scalability and future improvements

The device list uses a dynamic array with capacity doubling, allowing it to grow as new devices are discovered without a fixed initial device limit. However, each incoming message requires a linear search by device ID which has O(n) lookup complexity for n known devices. The current approach was chosen to keep the implementation simple and suitable for the simulated workload within one week time limit.

A hash table indexed by device ID could provide average O(1) lookup and update operations, at the cost of additional implementation complexity. A configurable device limit could also help control memory consumption. These are potential future improvements.

Cross-platform support was considered using conditional compilation (#ifdef and platform-specific implementations). Since, Linux was selected as the main target to match the assignment requirements and keep the codebase simple and again suitable within one week time limit kept it simple.


## 9. Implementation highlights and improvements

- **Dynamic device management:** The device list uses dynamic memory allocation (`realloc`) instead of a fixed-size array. Its capacity doubles when needed and existing device records are updated without creating duplicates. Allocation failures and integer overflow are checked.
- **Telemetry validation:** Incoming messages are checked for required fields, data types, numeric ranges, valid device IDs, embedded or escaped NUL bytes, unexpected trailing data and consistency between the MQTT topic and JSON device ID.
- **Error handling and logging:** Invalid messages are rejected with detailed error reasons. When enabled, file logging records valid telemetry, alerts and rejected messages. Rejected topics are sanitized and limited in length before logging.
- **Connection recovery:** The monitor retries temporary connection failures at startup and automatically reconnects and subscribes again after a connection loss.
- **Thread synchronization:** A mutex protects shared device records, message counters and logging operations accessed by the main thread and MQTT callbacks.
- **Device summary and elapsed time:** The `d` key displays the latest state of all known devices, including elapsed time since the last received message using a monotonic clock.
- **Configurable alerts and interactive controls:** Alert thresholds are loaded from `thresholds.json` with default fallbacks. Logging can be toggled at runtime using the `l` key.
- **Graceful shutdown:** SIGINT and SIGTERM handling allow the network loop to stop and allocated resources, JSON objects and open files to be released appropriately.
- **Testing and automation:** 108 unit checks cover core modules, with an MQTT smoke test for end-to-end communication and a manually triggered GitHub Actions workflow.
- **Terminal display:** Timestamped telemetry and its associated alerts are grouped together. Alerts are highlighted in red in supported interactive terminals, while log files remain plain text.
- **Simplified setup:** Makefile targets handle system dependencies, the Python virtual environment and simulator execution.
