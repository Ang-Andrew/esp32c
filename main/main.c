#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

static const char *TAG = "esp32c";

void app_main(void)
{
    int counter = 0;

    while (true) {
        ESP_LOGI(TAG, "Hello from ESP-IDF C! counter=%d", counter++);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
