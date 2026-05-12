/**
 * @file Topics.h
 * @author hoffy98
 * @brief 
 * @date 2026-05-09
 */
#pragma once

#define TOPIC_ROOT "meters/energy"
#define TOPIC_DEVICE TOPIC_ROOT "/0"
#define TOPIC_DEVICE_STATUS TOPIC_DEVICE "/status"
#define TOPIC_DEVICE_STATUS_WIFI TOPIC_DEVICE_STATUS "/wifi"
#define TOPIC_DEVICE_UART TOPIC_DEVICE "/uart"
#define TOPIC_DEVICE_UART_RX TOPIC_DEVICE_UART "/rx"
#define TOPIC_DEVICE_UART_TX TOPIC_DEVICE_UART "/tx"
#define TOPIC_DEVICE_SML TOPIC_DEVICE "/sml"