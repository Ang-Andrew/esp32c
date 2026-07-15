idf_component_register(SRCS "app_main.c"
                       INCLUDE_DIRS "."
                       REQUIRES
                           battery_monitor
                           door_sensor
                           mqtt_reporter
                           nvs_flash
                           sleep_manager
                           wifi_manager)
