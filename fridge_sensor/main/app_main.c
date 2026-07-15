#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "battery_monitor.h"
#include "door_sensor.h"
#include "esp_attr.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "nvs_flash.h"
#include "sleep_manager.h"
#include "wifi_manager.h"
#include "mqtt_reporter.h"

#define USEC_PER_SECOND 1000000ULL
#define WAKEUP_CAUSE_BIT(cause) (1UL << (cause))

#ifdef CONFIG_FRIDGE_REED_INTERNAL_PULLUP
#define FRIDGE_REED_INTERNAL_PULLUP_ENABLED true
#else
#define FRIDGE_REED_INTERNAL_PULLUP_ENABLED false
#endif

#ifdef CONFIG_FRIDGE_REED_INTERNAL_PULLDOWN
#define FRIDGE_REED_INTERNAL_PULLDOWN_ENABLED true
#else
#define FRIDGE_REED_INTERNAL_PULLDOWN_ENABLED false
#endif

#ifdef CONFIG_FRIDGE_HOME_ASSISTANT_DISCOVERY
#define FRIDGE_HOME_ASSISTANT_DISCOVERY_ENABLED true
#else
#define FRIDGE_HOME_ASSISTANT_DISCOVERY_ENABLED false
#endif

static const char *TAG = "fridge_sensor";

static RTC_DATA_ATTR bool s_door_open_reported;
static RTC_DATA_ATTR bool s_left_open_reported;
static RTC_DATA_ATTR bool s_discovery_reported;
static RTC_DATA_ATTR uint32_t s_boots_since_cold_start;

static uint32_t wakeup_causes(void)
{
    return esp_sleep_get_wakeup_causes();
}

static void reset_rtc_state_if_cold_boot(void)
{
    if (wakeup_causes() == 0) {
        s_door_open_reported = false;
        s_left_open_reported = false;
        s_discovery_reported = false;
        s_boots_since_cold_start = 0;
    }

    s_boots_since_cold_start++;
}

static const char *wakeup_causes_name(uint32_t causes)
{
    if (causes == 0) {
        return "cold_boot";
    }
    if (causes & WAKEUP_CAUSE_BIT(ESP_SLEEP_WAKEUP_TIMER)) {
        return "timer";
    }
    if (causes & WAKEUP_CAUSE_BIT(ESP_SLEEP_WAKEUP_GPIO)) {
        return "gpio";
    }
    return "other";
}

static esp_err_t publish_state(bool door_open, bool left_open)
{
    battery_reading_t battery = {0};
    int rssi = 0;
    const bool publish_discovery =
        FRIDGE_HOME_ASSISTANT_DISCOVERY_ENABLED && !s_discovery_reported;

    ESP_RETURN_ON_ERROR(battery_monitor_read(&battery), TAG, "read battery");
    ESP_RETURN_ON_ERROR(wifi_manager_connect(CONFIG_FRIDGE_WIFI_CONNECT_TIMEOUT_MS), TAG, "connect Wi-Fi");
    ESP_RETURN_ON_ERROR(wifi_manager_get_rssi(&rssi), TAG, "get RSSI");

    mqtt_report_t report = {
        .device_id = CONFIG_FRIDGE_MQTT_DEVICE_ID,
        .base_topic = CONFIG_FRIDGE_MQTT_BASE_TOPIC,
        .discovery_prefix = CONFIG_FRIDGE_HOME_ASSISTANT_DISCOVERY_PREFIX,
        .door_open = door_open,
        .left_open = left_open,
        .battery_mv = battery.battery_mv,
        .battery_percent = battery.percent,
        .rssi = rssi,
        .wake_count = s_boots_since_cold_start,
        .wakeup_cause = wakeup_causes_name(wakeup_causes()),
    };

    esp_err_t err = mqtt_reporter_publish(&report, publish_discovery);
    wifi_manager_disconnect();
    if (err == ESP_OK && publish_discovery) {
        s_discovery_reported = true;
    }
    return err;
}

static void try_publish_state(bool door_open, bool left_open)
{
    const esp_err_t err = publish_state(door_open, left_open);
    if (err != ESP_OK) {
        ESP_LOGE(TAG,
                 "publish failed for door=%s left_open=%s: %s",
                 door_open ? "open" : "closed",
                 left_open ? "true" : "false",
                 esp_err_to_name(err));
    }
}

static void sleep_until_open_or_heartbeat(void)
{
    const uint64_t heartbeat_us = CONFIG_FRIDGE_BATTERY_HEARTBEAT_SEC > 0
                                      ? (uint64_t)CONFIG_FRIDGE_BATTERY_HEARTBEAT_SEC * USEC_PER_SECOND
                                      : 0;
    sleep_manager_enter_deep_sleep(CONFIG_FRIDGE_REED_GPIO, true, heartbeat_us);
}

static void sleep_until_closed_or_left_open_check(void)
{
    const uint64_t left_open_us = (uint64_t)CONFIG_FRIDGE_LEFT_OPEN_DELAY_SEC * USEC_PER_SECOND;
    sleep_manager_enter_deep_sleep(CONFIG_FRIDGE_REED_GPIO, false, left_open_us);
}

static void sleep_until_closed(void)
{
    sleep_manager_enter_deep_sleep(CONFIG_FRIDGE_REED_GPIO, false, 0);
}

void app_main(void)
{
    reset_rtc_state_if_cold_boot();

    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    ESP_ERROR_CHECK(door_sensor_init(&(door_sensor_config_t){
        .gpio_num = CONFIG_FRIDGE_REED_GPIO,
        .open_level = CONFIG_FRIDGE_REED_OPEN_LEVEL_HIGH ? 1 : 0,
        .debounce_ms = CONFIG_FRIDGE_DEBOUNCE_MS,
        .pullup_enabled = FRIDGE_REED_INTERNAL_PULLUP_ENABLED,
        .pulldown_enabled = FRIDGE_REED_INTERNAL_PULLDOWN_ENABLED,
    }));
    ESP_ERROR_CHECK(battery_monitor_init(&(battery_monitor_config_t){
        .adc_channel = CONFIG_FRIDGE_BATTERY_ADC_CHANNEL,
        .divider_top_ohms = CONFIG_FRIDGE_BATTERY_DIVIDER_TOP_OHMS,
        .divider_bottom_ohms = CONFIG_FRIDGE_BATTERY_DIVIDER_BOTTOM_OHMS,
        .empty_mv = CONFIG_FRIDGE_BATTERY_EMPTY_MV,
        .full_mv = CONFIG_FRIDGE_BATTERY_FULL_MV,
    }));
    ESP_ERROR_CHECK(wifi_manager_init(CONFIG_FRIDGE_WIFI_SSID, CONFIG_FRIDGE_WIFI_PASSWORD));
    ESP_ERROR_CHECK(mqtt_reporter_init(CONFIG_FRIDGE_MQTT_BROKER_URI,
                                       CONFIG_FRIDGE_MQTT_USERNAME,
                                       CONFIG_FRIDGE_MQTT_PASSWORD));

    const bool door_open = door_sensor_is_open();
    const uint32_t causes = wakeup_causes();

    ESP_LOGI(TAG, "wake=%s door=%s door_reported=%d left_open_reported=%d wake_count=%lu",
             wakeup_causes_name(causes),
             door_open ? "open" : "closed",
             s_door_open_reported,
             s_left_open_reported,
             (unsigned long)s_boots_since_cold_start);

    if (!door_open) {
        if (s_door_open_reported || s_left_open_reported ||
            (causes & WAKEUP_CAUSE_BIT(ESP_SLEEP_WAKEUP_TIMER))) {
            try_publish_state(false, false);
        }
        s_door_open_reported = false;
        s_left_open_reported = false;
        sleep_until_open_or_heartbeat();
    }

    if (!s_door_open_reported) {
        try_publish_state(true, false);
        s_door_open_reported = true;
        s_left_open_reported = false;
        sleep_until_closed_or_left_open_check();
    }

    if (!s_left_open_reported) {
        try_publish_state(true, true);
        s_left_open_reported = true;
    }

    sleep_until_closed();
}
