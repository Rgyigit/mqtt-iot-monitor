set -euo pipefail
work=$(mktemp -d)
monitor_pid=''
subscriber_pid=''
cleanup() {
    if [[ -n "$monitor_pid" ]]; then kill -KILL "$monitor_pid" 2>/dev/null || true; wait "$monitor_pid" 2>/dev/null || true; fi
    if [[ -n "$subscriber_pid" ]]; then kill "$subscriber_pid" 2>/dev/null || true; wait "$subscriber_pid" 2>/dev/null || true; fi
    rm -rf "$work"
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
wait_for() {
    local pattern=$1 file=$2
    for ((i=0;i<100;i++)); do
        if grep -Fq "$pattern" "$file"; then return 0; fi
        sleep 0.1
    done
    cat "$file" >&2
    echo "Timed out waiting for: $pattern" >&2
    return 1
}

stdbuf -oL mosquitto_sub -h localhost -t 'iot/devices/sensor_smoke_02/alert' -C 3 -W 15 -d >"$work/alerts" 2>&1 &
subscriber_pid=$!
wait_for 'received SUBACK' "$work/alerts"
./iot_monitor -H localhost -P 1883 -o "$work/monitor.log" </dev/null >"$work/output" 2>&1 &
monitor_pid=$!
wait_for '[INFO] Subscribed to iot/devices/+/telemetry' "$work/output"
mosquitto_pub -h localhost -t 'iot/devices/sensor_smoke_01/telemetry' -m '{"device_id":"sensor_smoke_01","temperature":24.5,"humidity":56.2,"battery":85,"timestamp":1794301200}'
mosquitto_pub -h localhost -t 'iot/devices/sensor_smoke_02/telemetry' -m '{"device_id":"sensor_smoke_02","temperature":34.8,"humidity":85,"battery":15,"timestamp":1794301201}'
mosquitto_pub -h localhost -t 'iot/devices/sensor_smoke_01/telemetry' -m '{broken'
mosquitto_pub -h localhost -t 'iot/devices/sensor_smoke_wrong/telemetry' -m '{"device_id":"sensor_smoke_01","temperature":24.5,"humidity":56.2,"battery":85,"timestamp":1794301202}'
wait_for 'Invalid JSON syntax' "$work/output"
wait_for 'Device ID does not match telemetry topic' "$work/output"
wait "$subscriber_pid"
subscriber_pid=''
python3 - "$work/alerts" <<'PY'
import json, sys
with open(sys.argv[1]) as f:
    alerts = [json.loads(line) for line in f if line.startswith('{')]
assert len(alerts) == 3, alerts
assert {a['alert']: a['value'] for a in alerts} == {'HIGH_TEMPERATURE': 34.8, 'HIGH_HUMIDITY': 85, 'LOW_BATTERY': 15}, alerts
assert all(a['device_id'] == 'sensor_smoke_02' and a['timestamp'] == 1794301201 for a in alerts), alerts
print('Alert JSON checks passed')
PY
kill -TERM "$monitor_pid"

for ((i=0;i<100;i++)); do
    if ! kill -0 "$monitor_pid" 2>/dev/null; then break; fi
    sleep 0.1
done
if kill -0 "$monitor_pid" 2>/dev/null; then
    echo 'Monitor did not shut down' >&2
    kill -KILL "$monitor_pid" 2>/dev/null || true
    exit 1
fi
wait "$monitor_pid"
monitor_pid=''
cat "$work/output"
grep -Fx 'Total messages: 4' "$work/output"
grep -Fx 'Valid messages: 2' "$work/output"
grep -Fx 'Invalid messages: 2' "$work/output"
grep -Fx 'Total devices: 2' "$work/output"

if [[ $(grep -Ec '^Last message: [0-9]+ (s|seconds) ago$' "$work/output") -ne 2 ]]; then
    echo 'Missing elapsed time in device summary' >&2
    exit 1
fi
grep -Fx '[INFO] Shutdown complete' "$work/output"
grep -F 'Device: sensor_smoke_01' "$work/monitor.log"
grep -F 'LOW_BATTERY' "$work/monitor.log"
grep -F 'REJECTED: topic=iot/devices/sensor_smoke_01/telemetry | reason=Invalid JSON syntax' "$work/monitor.log"
grep -F 'REJECTED: topic=iot/devices/sensor_smoke_wrong/telemetry | reason=Device ID does not match telemetry topic' "$work/monitor.log"
if [[ $(grep -c 'REJECTED: topic=' "$work/monitor.log") -ne 2 ]]; then
    echo 'Expected exactly two rejected message records' >&2
    exit 1
fi
if grep -q $'\033' "$work/monitor.log"; then
    echo 'Unexpected ANSI escape sequence in log' >&2
    exit 1
fi
echo 'MQTT smoke test passed'
