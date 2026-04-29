cmake_minimum_required(VERSION 3.13.1)

set(BOARD xiao_esp32s3/esp32s3/procpu)
set(EXTRA_CONF_FILE ${CMAKE_CURRENT_SOURCE_DIR}/boards/xiao_esp32s3.conf)
set(EXTRA_DTC_OVERLAY_FILE ${CMAKE_CURRENT_SOURCE_DIR}/boards/xiao_esp32s3.overlay)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})

project(app LANGUAGES CXX)

target_sources(app PRIVATE src/main.cpp)