#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const char *device_id;
    const char *base_topic;
    const char *discovery_prefix;
    bool door_open;
    bool left_open;
    uint32_t battery_mv;
    uint8_t battery_percent;
    int rssi;
    uint32_t wake_count;
    const char *wakeup_cause;
} mqtt_report_t;

esp_err_t mqtt_reporter_init(const char *broker_uri, const char *username, const char *password);
esp_err_t mqtt_reporter_publish(const mqtt_report_t *report, bool publish_discovery);

#ifdef __cplusplus
}
#endif
