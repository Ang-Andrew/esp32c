#pragma once

#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t wifi_manager_init(const char *ssid, const char *password);
esp_err_t wifi_manager_connect(uint32_t timeout_ms);
esp_err_t wifi_manager_get_rssi(int *rssi);
void wifi_manager_disconnect(void);

#ifdef __cplusplus
}
#endif
