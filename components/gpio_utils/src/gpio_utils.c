#include "gpio_utils.h"

#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define GPIO_UTILS_DEBOUNCE_SAMPLE_MS 1U

esp_err_t gpio_utils_config_output(gpio_num_t gpio_num, bool initial_level)
{
    if (!GPIO_IS_VALID_OUTPUT_GPIO(gpio_num)) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t err = gpio_reset_pin(gpio_num);
    if (err != ESP_OK) {
        return err;
    }

    err = gpio_set_level(gpio_num, initial_level ? 1 : 0);
    if (err != ESP_OK) {
        return err;
    }

    return gpio_set_direction(gpio_num, GPIO_MODE_OUTPUT);
}

esp_err_t gpio_utils_write(gpio_num_t gpio_num, bool level)
{
    if (!GPIO_IS_VALID_OUTPUT_GPIO(gpio_num)) {
        return ESP_ERR_INVALID_ARG;
    }

    return gpio_set_level(gpio_num, level ? 1 : 0);
}

esp_err_t gpio_utils_config_input(gpio_num_t gpio_num,
                                  bool pullup_enabled,
                                  bool pulldown_enabled)
{
    if (!GPIO_IS_VALID_GPIO(gpio_num) || (pullup_enabled && pulldown_enabled)) {
        return ESP_ERR_INVALID_ARG;
    }

    gpio_config_t config = {
        .pin_bit_mask = 1ULL << gpio_num,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = pullup_enabled ? GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE,
        .pull_down_en = pulldown_enabled ? GPIO_PULLDOWN_ENABLE : GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };

    return gpio_config(&config);
}

esp_err_t gpio_utils_read(gpio_num_t gpio_num, int *level)
{
    if (level == NULL || !GPIO_IS_VALID_GPIO(gpio_num)) {
        return ESP_ERR_INVALID_ARG;
    }

    *level = gpio_get_level(gpio_num);
    return ESP_OK;
}

esp_err_t gpio_utils_read_debounced(gpio_num_t gpio_num,
                                    uint32_t stable_time_ms,
                                    uint32_t timeout_ms,
                                    int *level)
{
    if (level == NULL || !GPIO_IS_VALID_GPIO(gpio_num)) {
        return ESP_ERR_INVALID_ARG;
    }

    int current_level = gpio_get_level(gpio_num);
    int stable_level = current_level;
    int64_t stable_since_us = esp_timer_get_time();
    const int64_t start_us = stable_since_us;
    const int64_t required_stable_us = (int64_t)stable_time_ms * 1000;
    const int64_t timeout_us = (int64_t)timeout_ms * 1000;

    while (true) {
        const int64_t now_us = esp_timer_get_time();

        if (now_us - stable_since_us >= required_stable_us) {
            *level = stable_level;
            return ESP_OK;
        }

        if (timeout_ms > 0 && now_us - start_us >= timeout_us) {
            return ESP_ERR_TIMEOUT;
        }

        vTaskDelay(pdMS_TO_TICKS(GPIO_UTILS_DEBOUNCE_SAMPLE_MS));

        current_level = gpio_get_level(gpio_num);
        if (current_level != stable_level) {
            stable_level = current_level;
            stable_since_us = esp_timer_get_time();
        }
    }
}
