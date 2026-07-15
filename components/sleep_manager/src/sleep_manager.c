#include "sleep_manager.h"

#include "esp_check.h"
#include "esp_log.h"
#include "esp_sleep.h"

static const char *TAG = "sleep_manager";

void sleep_manager_enter_deep_sleep(gpio_num_t wake_gpio,
                                    bool wake_on_high,
                                    uint64_t timer_wakeup_us)
{
    ESP_ERROR_CHECK(esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL));

    ESP_ERROR_CHECK(esp_sleep_enable_gpio_wakeup_on_hp_periph_powerdown(
        1ULL << wake_gpio,
        wake_on_high ? ESP_GPIO_WAKEUP_GPIO_HIGH : ESP_GPIO_WAKEUP_GPIO_LOW));

    if (timer_wakeup_us > 0) {
        ESP_ERROR_CHECK(esp_sleep_enable_timer_wakeup(timer_wakeup_us));
    }

    ESP_LOGI(TAG,
             "deep sleep: GPIO%d %s%s%llu us",
             wake_gpio,
             wake_on_high ? "HIGH" : "LOW",
             timer_wakeup_us > 0 ? " or timer " : "",
             (unsigned long long)timer_wakeup_us);

    esp_deep_sleep_start();
}
