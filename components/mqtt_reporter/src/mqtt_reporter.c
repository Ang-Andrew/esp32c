#include "mqtt_reporter.h"

#include <stdio.h>
#include <string.h>

#include "esp_check.h"
#include "esp_event.h"
#include "esp_log.h"
#include "mqtt_client.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"

#define MQTT_CONNECTED_BIT BIT0
#define MQTT_TIMEOUT_MS 10000
#define MQTT_FLUSH_MS 250

static const char *TAG = "mqtt_reporter";

static char s_broker_uri[128];
static char s_username[64];
static char s_password[64];
static EventGroupHandle_t s_event_group;
static bool s_initialized;

static void mqtt_event_handler(void *handler_args,
                               esp_event_base_t base,
                               int32_t event_id,
                               void *event_data)
{
    (void)handler_args;
    (void)base;
    (void)event_data;

    if (event_id == MQTT_EVENT_CONNECTED) {
        xEventGroupSetBits(s_event_group, MQTT_CONNECTED_BIT);
    }
}

static esp_err_t publish(esp_mqtt_client_handle_t client,
                         const char *topic,
                         const char *payload,
                         bool retain)
{
    const int msg_id = esp_mqtt_client_publish(client, topic, payload, 0, 1, retain);
    ESP_RETURN_ON_FALSE(msg_id >= 0, ESP_FAIL, TAG, "publish %s failed", topic);
    return ESP_OK;
}

static esp_err_t publish_binary_discovery(esp_mqtt_client_handle_t client,
                                          const mqtt_report_t *report,
                                          const char *object_id,
                                          const char *name,
                                          const char *json_key,
                                          const char *device_class)
{
    char topic[192];
    char payload[768];

    snprintf(topic,
             sizeof(topic),
             "%s/binary_sensor/%s/%s/config",
             report->discovery_prefix,
             report->device_id,
             object_id);
    snprintf(payload,
             sizeof(payload),
             "{\"name\":\"%s\",\"unique_id\":\"%s_%s\","
             "\"state_topic\":\"%s/state\",\"value_template\":\"{{ value_json.%s }}\","
             "\"payload_on\":\"true\",\"payload_off\":\"false\",\"device_class\":\"%s\","
             "\"device\":{\"identifiers\":[\"%s\"],\"name\":\"Fridge Sensor\",\"manufacturer\":\"andrewang\",\"model\":\"ESP32-C3 SuperMini\"}}",
             name,
             report->device_id,
             object_id,
             report->base_topic,
             json_key,
             device_class,
             report->device_id);

    return publish(client, topic, payload, true);
}

static esp_err_t publish_sensor_discovery(esp_mqtt_client_handle_t client,
                                          const mqtt_report_t *report,
                                          const char *object_id,
                                          const char *name,
                                          const char *json_key,
                                          const char *unit,
                                          const char *device_class,
                                          const char *state_class)
{
    char topic[192];
    char payload[768];

    snprintf(topic,
             sizeof(topic),
             "%s/sensor/%s/%s/config",
             report->discovery_prefix,
             report->device_id,
             object_id);
    snprintf(payload,
             sizeof(payload),
             "{\"name\":\"%s\",\"unique_id\":\"%s_%s\","
             "\"state_topic\":\"%s/state\",\"value_template\":\"{{ value_json.%s }}\","
             "\"unit_of_measurement\":\"%s\",\"device_class\":\"%s\",\"state_class\":\"%s\","
             "\"device\":{\"identifiers\":[\"%s\"],\"name\":\"Fridge Sensor\",\"manufacturer\":\"andrewang\",\"model\":\"ESP32-C3 SuperMini\"}}",
             name,
             report->device_id,
             object_id,
             report->base_topic,
             json_key,
             unit,
             device_class,
             state_class,
             report->device_id);

    return publish(client, topic, payload, true);
}

static esp_err_t publish_discovery(esp_mqtt_client_handle_t client, const mqtt_report_t *report)
{
    ESP_RETURN_ON_ERROR(publish_binary_discovery(client,
                                                report,
                                                "door",
                                                "Fridge Door",
                                                "door_open",
                                                "door"),
                        TAG,
                        "door discovery");
    ESP_RETURN_ON_ERROR(publish_binary_discovery(client,
                                                report,
                                                "left_open",
                                                "Fridge Left Open",
                                                "left_open",
                                                "problem"),
                        TAG,
                        "left-open discovery");
    ESP_RETURN_ON_ERROR(publish_sensor_discovery(client,
                                                report,
                                                "battery",
                                                "Fridge Battery",
                                                "battery_percent",
                                                "%",
                                                "battery",
                                                "measurement"),
                        TAG,
                        "battery discovery");
    ESP_RETURN_ON_ERROR(publish_sensor_discovery(client,
                                                report,
                                                "battery_voltage",
                                                "Fridge Battery Voltage",
                                                "battery_v",
                                                "V",
                                                "voltage",
                                                "measurement"),
                        TAG,
                        "battery voltage discovery");
    ESP_RETURN_ON_ERROR(publish_sensor_discovery(client,
                                                report,
                                                "wifi_rssi",
                                                "Fridge WiFi RSSI",
                                                "rssi",
                                                "dBm",
                                                "signal_strength",
                                                "measurement"),
                        TAG,
                        "RSSI discovery");
    return ESP_OK;
}

esp_err_t mqtt_reporter_init(const char *broker_uri, const char *username, const char *password)
{
    ESP_RETURN_ON_FALSE(broker_uri != NULL && broker_uri[0] != '\0',
                        ESP_ERR_INVALID_ARG,
                        TAG,
                        "broker URI is empty");

    if (s_initialized) {
        return ESP_OK;
    }

    strlcpy(s_broker_uri, broker_uri, sizeof(s_broker_uri));
    strlcpy(s_username, username != NULL ? username : "", sizeof(s_username));
    strlcpy(s_password, password != NULL ? password : "", sizeof(s_password));

    s_event_group = xEventGroupCreate();
    ESP_RETURN_ON_FALSE(s_event_group != NULL, ESP_ERR_NO_MEM, TAG, "event group");

    s_initialized = true;
    return ESP_OK;
}

esp_err_t mqtt_reporter_publish(const mqtt_report_t *report, bool publish_ha_discovery)
{
    ESP_RETURN_ON_FALSE(s_initialized, ESP_ERR_INVALID_STATE, TAG, "not initialized");
    ESP_RETURN_ON_FALSE(report != NULL, ESP_ERR_INVALID_ARG, TAG, "report is NULL");
    esp_err_t err = ESP_OK;
    bool client_started = false;

    esp_mqtt_client_config_t config = {
        .broker.address.uri = s_broker_uri,
    };

    if (s_username[0] != '\0') {
        config.credentials.username = s_username;
        config.credentials.authentication.password = s_password;
    }

    esp_mqtt_client_handle_t client = esp_mqtt_client_init(&config);
    ESP_RETURN_ON_FALSE(client != NULL, ESP_FAIL, TAG, "MQTT client init");

    xEventGroupClearBits(s_event_group, MQTT_CONNECTED_BIT);
    err = esp_mqtt_client_register_event(client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "register MQTT event failed: %s", esp_err_to_name(err));
        goto cleanup;
    }

    err = esp_mqtt_client_start(client);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "start MQTT failed: %s", esp_err_to_name(err));
        goto cleanup;
    }
    client_started = true;

    const EventBits_t bits = xEventGroupWaitBits(s_event_group,
                                                 MQTT_CONNECTED_BIT,
                                                 pdFALSE,
                                                 pdFALSE,
                                                 pdMS_TO_TICKS(MQTT_TIMEOUT_MS));
    if ((bits & MQTT_CONNECTED_BIT) == 0) {
        ESP_LOGE(TAG, "MQTT connect timeout");
        err = ESP_ERR_TIMEOUT;
        goto cleanup;
    }

    if (publish_ha_discovery) {
        err = publish_discovery(client, report);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "publish discovery failed: %s", esp_err_to_name(err));
            goto cleanup;
        }
    }

    char topic[160];
    char payload[512];
    snprintf(topic, sizeof(topic), "%s/state", report->base_topic);
    snprintf(payload,
             sizeof(payload),
             "{\"device_id\":\"%s\",\"door_open\":%s,\"left_open\":%s,"
             "\"battery_mv\":%lu,\"battery_v\":%.3f,\"battery_percent\":%u,"
             "\"rssi\":%d,\"wake_count\":%lu,\"wakeup_cause\":\"%s\"}",
             report->device_id,
             report->door_open ? "true" : "false",
             report->left_open ? "true" : "false",
             (unsigned long)report->battery_mv,
             (double)report->battery_mv / 1000.0,
             report->battery_percent,
             report->rssi,
             (unsigned long)report->wake_count,
             report->wakeup_cause);

    err = publish(client, topic, payload, true);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "publish state failed: %s", esp_err_to_name(err));
        goto cleanup;
    }

    snprintf(topic, sizeof(topic), "%s/status", report->base_topic);
    err = publish(client, topic, "sleeping", true);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "publish status failed: %s", esp_err_to_name(err));
        goto cleanup;
    }

    vTaskDelay(pdMS_TO_TICKS(MQTT_FLUSH_MS));

cleanup:
    if (client_started) {
        esp_mqtt_client_stop(client);
    }
    esp_mqtt_client_destroy(client);
    return err;
}
