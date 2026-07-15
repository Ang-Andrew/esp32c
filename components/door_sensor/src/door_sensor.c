#include "door_sensor.h"

#include "esp_check.h"
#include "gpio_utils.h"

static const char *TAG = "door_sensor";

static door_sensor_config_t s_config;

esp_err_t door_sensor_init(const door_sensor_config_t *config)
{
    ESP_RETURN_ON_FALSE(config != NULL, ESP_ERR_INVALID_ARG, TAG, "config is NULL");
    ESP_RETURN_ON_FALSE(config->open_level == 0 || config->open_level == 1,
                        ESP_ERR_INVALID_ARG, TAG, "open_level must be 0 or 1");

    s_config = *config;

    return gpio_utils_config_input(s_config.gpio_num,
                                   s_config.pullup_enabled,
                                   s_config.pulldown_enabled);
}

bool door_sensor_is_open(void)
{
    int level = 0;

    ESP_ERROR_CHECK(gpio_utils_read_debounced(s_config.gpio_num,
                                              s_config.debounce_ms,
                                              0,
                                              &level));
    return level == s_config.open_level;
}

gpio_num_t door_sensor_gpio(void)
{
    return s_config.gpio_num;
}
