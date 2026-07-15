#include "battery_monitor.h"

#include "esp_check.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"

static const char *TAG = "battery_monitor";

static battery_monitor_config_t s_config;
static adc_oneshot_unit_handle_t s_adc_unit;
static adc_cali_handle_t s_cali_handle;
static bool s_calibrated;

static uint8_t battery_percent(uint32_t battery_mv)
{
    if (battery_mv <= s_config.empty_mv) {
        return 0;
    }
    if (battery_mv >= s_config.full_mv) {
        return 100;
    }

    return (uint8_t)(((battery_mv - s_config.empty_mv) * 100U) /
                     (s_config.full_mv - s_config.empty_mv));
}

static esp_err_t init_calibration(void)
{
#if ADC_CALI_SCHEME_LINE_FITTING_SUPPORTED
    adc_cali_line_fitting_config_t cali_config = {
        .unit_id = ADC_UNIT_1,
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };

    esp_err_t err = adc_cali_create_scheme_line_fitting(&cali_config, &s_cali_handle);
    if (err == ESP_OK) {
        s_calibrated = true;
    }
    return err == ESP_ERR_NOT_SUPPORTED ? ESP_OK : err;
#else
    return ESP_OK;
#endif
}

esp_err_t battery_monitor_init(const battery_monitor_config_t *config)
{
    ESP_RETURN_ON_FALSE(config != NULL, ESP_ERR_INVALID_ARG, TAG, "config is NULL");
    ESP_RETURN_ON_FALSE(config->divider_bottom_ohms > 0, ESP_ERR_INVALID_ARG, TAG, "bottom resistor is 0");
    ESP_RETURN_ON_FALSE(config->full_mv > config->empty_mv, ESP_ERR_INVALID_ARG, TAG, "invalid battery range");

    s_config = *config;

    adc_oneshot_unit_init_cfg_t unit_config = {
        .unit_id = ADC_UNIT_1,
    };
    ESP_RETURN_ON_ERROR(adc_oneshot_new_unit(&unit_config, &s_adc_unit), TAG, "new ADC unit");

    adc_oneshot_chan_cfg_t channel_config = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .atten = ADC_ATTEN_DB_12,
    };
    ESP_RETURN_ON_ERROR(adc_oneshot_config_channel(s_adc_unit,
                                                   s_config.adc_channel,
                                                   &channel_config),
                        TAG,
                        "config ADC channel");

    return init_calibration();
}

esp_err_t battery_monitor_read(battery_reading_t *reading)
{
    ESP_RETURN_ON_FALSE(reading != NULL, ESP_ERR_INVALID_ARG, TAG, "reading is NULL");

    int raw = 0;
    ESP_RETURN_ON_ERROR(adc_oneshot_read(s_adc_unit, s_config.adc_channel, &raw), TAG, "read ADC");

    int adc_mv = 0;
    if (s_calibrated) {
        ESP_RETURN_ON_ERROR(adc_cali_raw_to_voltage(s_cali_handle, raw, &adc_mv), TAG, "calibrate ADC");
    } else {
        adc_mv = (raw * 2500) / 4095;
    }

    const uint64_t battery_mv = ((uint64_t)adc_mv *
                                 (s_config.divider_top_ohms + s_config.divider_bottom_ohms)) /
                                s_config.divider_bottom_ohms;

    reading->raw = raw;
    reading->adc_mv = (uint32_t)adc_mv;
    reading->battery_mv = (uint32_t)battery_mv;
    reading->percent = battery_percent(reading->battery_mv);
    return ESP_OK;
}
