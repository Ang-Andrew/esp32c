#include <stdbool.h>

#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "gpio_utils.h"

#define BLINK_PERIOD_MS 500

static const char *TAG = "blinky";

static void led_write(bool on)
{
    int level = on ? 1 : 0;

#if CONFIG_BLINK_ACTIVE_LOW
    level = !level;
#endif

    ESP_ERROR_CHECK(gpio_utils_write(CONFIG_BLINK_GPIO, level));
}

void app_main(void)
{
    bool initial_level = false;

#if CONFIG_BLINK_ACTIVE_LOW
    initial_level = true;
#endif

    ESP_ERROR_CHECK(gpio_utils_config_output(CONFIG_BLINK_GPIO, initial_level));

    ESP_LOGI(TAG, "Blinking GPIO %d", CONFIG_BLINK_GPIO);

    while (true) {
        led_write(true);
        vTaskDelay(pdMS_TO_TICKS(BLINK_PERIOD_MS));

        led_write(false);
        vTaskDelay(pdMS_TO_TICKS(BLINK_PERIOD_MS));
    }
}
