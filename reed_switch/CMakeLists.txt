cmake_minimum_required(VERSION 3.16)

if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/../components/gpio_utils")
    list(APPEND EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/../components/gpio_utils")
endif()

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(reed_switch)
