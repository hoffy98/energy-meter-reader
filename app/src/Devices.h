/**
 * @file Devices.h
 * @author hoffy98
 * @brief 
 * @date 2026-05-06
 */
#pragma once
#include <zephyr/drivers/gpio.h>

#define LED0_NODE DT_ALIAS(led0)
const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED0_NODE, gpios);
const struct device* uart_device = DEVICE_DT_GET(DT_NODELABEL(uart0));