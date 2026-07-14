#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "driver/gpio.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Configure a GPIO as a digital output.
 *
 * The pin is reset before configuration so previous pull, interrupt, or sleep
 * settings do not leak in from earlier code.
 *
 * @param gpio_num GPIO number to configure. Must support output.
 * @param initial_level Initial output level: true for high, false for low.
 *
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG for an invalid output GPIO,
 *         or an ESP-IDF GPIO driver error.
 */
esp_err_t gpio_utils_config_output(gpio_num_t gpio_num, bool initial_level);

/**
 * @brief Set a digital output level.
 *
 * @param gpio_num GPIO number to write.
 * @param level Output level: true for high, false for low.
 *
 * @return ESP_OK on success or an ESP-IDF GPIO driver error.
 */
esp_err_t gpio_utils_write(gpio_num_t gpio_num, bool level);

/**
 * @brief Configure a GPIO as a digital input.
 *
 * @param gpio_num GPIO number to configure.
 * @param pullup_enabled Enable the internal pull-up resistor.
 * @param pulldown_enabled Enable the internal pull-down resistor.
 *
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG for an invalid GPIO or for
 *         enabling both pull-up and pull-down, or an ESP-IDF GPIO driver error.
 */
esp_err_t gpio_utils_config_input(gpio_num_t gpio_num,
                                  bool pullup_enabled,
                                  bool pulldown_enabled);

/**
 * @brief Read a GPIO level.
 *
 * @param gpio_num GPIO number to read.
 * @param level Receives 0 for low or 1 for high.
 *
 * @return ESP_OK on success or ESP_ERR_INVALID_ARG if level is NULL or the GPIO
 *         number is invalid.
 */
esp_err_t gpio_utils_read(gpio_num_t gpio_num, int *level);

/**
 * @brief Read a GPIO after it stays stable for a debounce period.
 *
 * This is a small blocking helper for buttons and reed switches. It samples the
 * pin every 1 ms and returns once the level has stayed unchanged for
 * stable_time_ms. If timeout_ms is 0, it waits forever.
 *
 * @param gpio_num GPIO number to read.
 * @param stable_time_ms Required stable time in milliseconds.
 * @param timeout_ms Maximum time to wait in milliseconds, or 0 for no timeout.
 * @param level Receives the stable level: 0 for low or 1 for high.
 *
 * @return ESP_OK on success, ESP_ERR_TIMEOUT if the level does not stabilize
 *         before timeout_ms, or ESP_ERR_INVALID_ARG for invalid arguments.
 */
esp_err_t gpio_utils_read_debounced(gpio_num_t gpio_num,
                                    uint32_t stable_time_ms,
                                    uint32_t timeout_ms,
                                    int *level);

#ifdef __cplusplus
}
#endif
