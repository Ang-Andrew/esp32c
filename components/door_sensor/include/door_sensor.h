#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "driver/gpio.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    gpio_num_t gpio_num;
    int open_level;
    uint32_t debounce_ms;
    bool pullup_enabled;
    bool pulldown_enabled;
} door_sensor_config_t;

esp_err_t door_sensor_init(const door_sensor_config_t *config);
bool door_sensor_is_open(void);
gpio_num_t door_sensor_gpio(void);

#ifdef __cplusplus
}
#endif
