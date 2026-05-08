cmake_minimum_required(VERSION 3.13.1)

# Board specific configuration
set(BOARD xiao_esp32s3/esp32s3/procpu)
set(EXTRA_CONF_FILE ${CMAKE_CURRENT_SOURCE_DIR}/boards/xiao_esp32s3.conf)
set(EXTRA_DTC_OVERLAY_FILE ${CMAKE_CURRENT_SOURCE_DIR}/boards/xiao_esp32s3.overlay)

# Extra configuration files
list(APPEND EXTRA_CONF_FILE ${CMAKE_CURRENT_SOURCE_DIR}/log.conf)
list(APPEND EXTRA_CONF_FILE ${CMAKE_CURRENT_SOURCE_DIR}/net.conf)
list(APPEND EXTRA_CONF_FILE ${CMAKE_CURRENT_SOURCE_DIR}/serial.conf)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})

project(app LANGUAGES CXX)

target_include_directories(app PRIVATE
  ./src
)

# Zephyr 4.4 introduced implicit void* -> typed pointer conversions in some
# inline functions (e.g. net_eth_get_hw_config in ethernet.h) that are valid C
# but rejected by C++ without -fpermissive. Remove once fixed upstream.
target_compile_options(app PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-fpermissive>)

add_subdirectory(src)
