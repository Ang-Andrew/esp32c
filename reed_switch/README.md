# reed_switch

ESP-IDF C project that lights an LED when a reed switch is triggered by a
nearby magnet.

Default behavior:

- Reed switch open, magnet far: LED off.
- Reed switch closed, magnet close: LED on.

## Default pins

- LED GPIO: 8
- LED polarity: active low
- Reed switch GPIO: 0

GPIO 0 is the default reed input because it is convenient on boards where the
same pin is labeled A0. It may also be a boot strapping pin, so if the board
has trouble booting while the reed switch is connected, disconnect the switch
during reset or choose another GPIO.

## Wiring

The default wiring assumes a normally-open reed switch connected between GPIO 0
and GND. The firmware enables the internal pull-up, so the input reads high
when the switch is open and low when the magnet closes the switch.

If your switch circuit drives the input high when triggered, disable
`Reed switch closes to ground` in `idf.py menuconfig`.

## Configuration

Activate ESP-IDF first, then:

```sh
cd ~/work/esp32c/reed_switch
idf.py set-target esp32c3
idf.py menuconfig
```

In `menuconfig`, open `Reed switch demo` to change:

- `LED GPIO number`
- `LED is active low`
- `Reed switch GPIO number`
- `Reed switch closes to ground`

This project consumes the shared `../components/gpio_utils` component when it is
present and uses it for GPIO configuration, writes, and debounced reed-switch
reads.

## Build

```sh
cd ~/work/esp32c/reed_switch
idf.py build
```

## Flash and monitor

```sh
idf.py -p /dev/cu.usbmodem11101 flash monitor
```

Exit the monitor with `Ctrl+]`.
