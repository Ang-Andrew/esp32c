#include <stdbool.h>

#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "gpio_utils.h"

#define POLL_PERIOD_MS 20

static const char *TAG = "reed_switch";

static void led_write(bool on)
{
    bool level = on;

#if CONFIG_REED_SWITCH_LED_ACTIVE_LOW
    level = !level;
#endif

    ESP_ERROR_CHECK(gpio_utils_write(CONFIG_REED_SWITCH_LED_GPIO, level));
}

static bool reed_switch_is_triggered(void)
{
    int level = 0;

    ESP_ERROR_CHECK(gpio_utils_read_debounced(CONFIG_REED_SWITCH_GPIO, POLL_PERIOD_MS, 0, &level));

#if CONFIG_REED_SWITCH_ACTIVE_LOW
    return level == 0;
#else
    return level != 0;
#endif
}

static void configure_led_gpio(void)
{
    bool off_level = false;

#if CONFIG_REED_SWITCH_LED_ACTIVE_LOW
    off_level = true;
#endif

    ESP_ERROR_CHECK(gpio_utils_config_output(CONFIG_REED_SWITCH_LED_GPIO, off_level));
}

static void configure_reed_gpio(void)
{
    ESP_ERROR_CHECK(gpio_utils_config_input(CONFIG_REED_SWITCH_GPIO,
                                            CONFIG_REED_SWITCH_ACTIVE_LOW,
                                            !CONFIG_REED_SWITCH_ACTIVE_LOW));
}

void app_main(void)
{
    configure_led_gpio();
    configure_reed_gpio();

    ESP_LOGI(TAG, "LED GPIO %d, reed switch GPIO %d",
             CONFIG_REED_SWITCH_LED_GPIO, CONFIG_REED_SWITCH_GPIO);
    ESP_LOGI(TAG, "Expected behavior: reed open -> LED off, reed triggered -> LED on");

    bool last_triggered = reed_switch_is_triggered();
    led_write(last_triggered);
    ESP_LOGI(TAG, "Reed switch %s", last_triggered ? "triggered" : "open");

    while (true) {
        const bool triggered = reed_switch_is_triggered();

        led_write(triggered);

        if (triggered != last_triggered) {
            ESP_LOGI(TAG, "Reed switch %s", triggered ? "triggered" : "open");
            last_triggered = triggered;
        }

        vTaskDelay(pdMS_TO_TICKS(POLL_PERIOD_MS));
    }
}
