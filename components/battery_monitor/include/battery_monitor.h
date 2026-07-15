#pragma once

#include <stdint.h>

#include "esp_err.h"
#include "hal/adc_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    adc_channel_t adc_channel;
    uint32_t divider_top_ohms;
    uint32_t divider_bottom_ohms;
    uint32_t empty_mv;
    uint32_t full_mv;
} battery_monitor_config_t;

typedef struct {
    int raw;
    uint32_t adc_mv;
    uint32_t battery_mv;
    uint8_t percent;
} battery_reading_t;

esp_err_t battery_monitor_init(const battery_monitor_config_t *config);
esp_err_t battery_monitor_read(battery_reading_t *reading);

#ifdef __cplusplus
}
#endif
