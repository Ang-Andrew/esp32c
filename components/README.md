# Shared ESP-IDF components

This directory holds reusable ESP-IDF components that can be used by projects in
this workspace.

## gpio_utils

Small GPIO helpers for plain digital input/output code:

- `gpio_utils_config_output()` resets and configures an output pin with an
  initial level.
- `gpio_utils_write()` writes a digital output level.
- `gpio_utils_config_input()` configures an input pin with optional pull-up or
  pull-down.
- `gpio_utils_read()` reads a pin level into an `int`.
- `gpio_utils_read_debounced()` blocks until a button or switch input stays
  stable for the requested debounce period.
