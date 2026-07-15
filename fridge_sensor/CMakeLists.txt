cmake_minimum_required(VERSION 3.16)

set(EXTRA_COMPONENT_DIRS
    "${CMAKE_CURRENT_LIST_DIR}/../components/gpio_utils"
    "${CMAKE_CURRENT_LIST_DIR}/../components/door_sensor"
    "${CMAKE_CURRENT_LIST_DIR}/../components/battery_monitor"
    "${CMAKE_CURRENT_LIST_DIR}/../components/wifi_manager"
    "${CMAKE_CURRENT_LIST_DIR}/../components/mqtt_reporter"
    "${CMAKE_CURRENT_LIST_DIR}/../components/sleep_manager")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(fridge_sensor)
