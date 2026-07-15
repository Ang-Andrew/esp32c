#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "driver/gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

void sleep_manager_enter_deep_sleep(gpio_num_t wake_gpio,
                                    bool wake_on_high,
                                    uint64_t timer_wakeup_us);

#ifdef __cplusplus
}
#endif
