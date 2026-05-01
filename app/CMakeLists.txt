cmake_minimum_required(VERSION 3.13.1)

# Board specific configuration
set(BOARD xiao_esp32s3/esp32s3/procpu)
set(EXTRA_CONF_FILE ${CMAKE_CURRENT_SOURCE_DIR}/boards/xiao_esp32s3.conf)
set(EXTRA_DTC_OVERLAY_FILE ${CMAKE_CURRENT_SOURCE_DIR}/boards/xiao_esp32s3.overlay)

# Extra configuration files
list(APPEND EXTRA_CONF_FILE ${CMAKE_CURRENT_SOURCE_DIR}/log.conf)
list(APPEND EXTRA_CONF_FILE ${CMAKE_CURRENT_SOURCE_DIR}/net.conf)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})

project(app LANGUAGES CXX)

target_include_directories(app PRIVATE
  ./src
)

add_subdirectory(src)
