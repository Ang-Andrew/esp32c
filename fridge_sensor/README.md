# fridge_sensor

Low-power ESP-IDF C firmware for an ESP32-C3 SuperMini fridge door sensor.

The firmware reports retained MQTT state for Home Assistant, which can then
bridge the entities into Apple Home with HomeKit Bridge. The ESP32-C3 stays in
deep sleep and wakes only for door transitions, the left-open timeout, and an
optional daily battery heartbeat.

## Hardware

- Board: HW-466AB ESP32-C3 SuperMini or compatible ESP32-C3 board.
- Power: 3xAAA into `5V` and `GND`.
- Optional protection: Schottky diode in series with battery positive if USB
  might be connected while batteries are installed.
- Reed switch: planned normally-open switch closed by the magnet when the fridge
  door is closed.
- Battery ADC divider: 1M top resistor and 330k bottom resistor.

Default wiring:

```text
Power:
  3xAAA +  ->  5V
  3xAAA -  ->  GND

Reed:
  3V3 ---- 1M ---- GPIO3 ---- reed switch ---- GND

Battery:
  5V / battery+ ---- 1M ---- GPIO0 ---- 330k ---- GND
```

Default behavior:

```text
GPIO3 LOW  = door closed
GPIO3 HIGH = door open
GPIO0      = battery voltage ADC input
```

## MQTT topics

The firmware publishes retained JSON state to:

```text
fridge/c3-01/state
```

Example:

```json
{
  "device_id": "fridge-c3-01",
  "door_open": true,
  "left_open": false,
  "battery_mv": 4210,
  "battery_v": 4.210,
  "battery_percent": 76,
  "rssi": -61,
  "wake_count": 12,
  "wakeup_cause": "gpio"
}
```

Home Assistant MQTT discovery is enabled by default. The exposed entities are:

- `binary_sensor.fridge_door`
- `binary_sensor.fridge_left_open`
- `sensor.fridge_battery`
- `sensor.fridge_battery_voltage`
- `sensor.fridge_wifi_rssi`

Do not use MQTT availability for the primary entities. This is a sleepy device;
it is expected to be disconnected most of the time.

## State machine

```text
Closed:
  deep sleep until reed GPIO goes high, with optional daily battery heartbeat

Opened:
  publish Fridge Door = open
  deep sleep until reed GPIO goes low or 10-minute timer expires

Closed before 10 minutes:
  publish Fridge Door = closed and Fridge Left Open = closed
  deep sleep until next open

Still open after 10 minutes:
  publish Fridge Left Open = open once
  deep sleep until reed GPIO goes low

Closed after alert:
  publish Fridge Door = closed and Fridge Left Open = closed
  deep sleep until next open
```

## Configure

```sh
cd ~/work/esp32c/fridge_sensor
cp sdkconfig.defaults.local.example sdkconfig.defaults.local
$EDITOR sdkconfig.defaults.local
```

Set Wi-Fi credentials in `sdkconfig.defaults.local`. That file is ignored by
git so SSID/passwords stay local.

Then choose an environment:

```sh
./tools/configure-profile.sh test
```

Available environments:

- `test`: USB-powered testing, 5-second left-open delay, 15-second heartbeat,
  internal reed pull-up enabled so GPIO3 can be tested with a jumper to GND.
- `prod`: installed battery sensor, 10-minute left-open delay, daily heartbeat,
  external 1M reed pull-up expected.

The environments are layered ESP-IDF defaults:

```text
sdkconfig.defaults
sdkconfig.defaults.<environment>
sdkconfig.defaults.local
```

## Build and flash

```sh
cd ~/work/esp32c/fridge_sensor
idf.py build
idf.py -p /dev/cu.usbmodemXXXX flash monitor
```
