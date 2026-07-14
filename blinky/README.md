# blinky

Small ESP-IDF C project that toggles one GPIO as a digital output.

The important hardware idea:

- A GPIO pin is configured as an output.
- The firmware writes logic level `1` or `0` to that pin.
- If an LED is connected to the pin through the right circuit, the LED turns on
  for one level and off for the other.

## Build

Activate ESP-IDF first, then:

```sh
cd ~/work/esp32c/blinky
idf.py set-target esp32c3
idf.py menuconfig
idf.py build
```

In `menuconfig`, open `Blinky` to change:

- `Blink GPIO number`
- `LED is active low`

Many ESP32-C3/C6 dev boards use GPIO 8 for an onboard LED, so this project
defaults to GPIO 8. If nothing blinks, check the exact board name or schematic.

## Flash and monitor

```sh
idf.py -p /dev/cu.usbmodem11101 flash monitor
```

Exit the monitor with `Ctrl+]`.
