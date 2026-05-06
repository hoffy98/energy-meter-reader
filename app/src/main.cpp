/**
 * @file main.cpp
 * @author hoffy98
 * @brief
 * @date 2026-04-29
 */
#include <stdio.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "Networking/Manager.h"
#include "Networking/WiFi.h"
#include <Kite/HTTP/Server.h>

LOG_MODULE_REGISTER(main, CONFIG_APP_LOG_LEVEL);

#define SLEEP_TIME_MS 5000

#define LED0_NODE DT_ALIAS(led0)
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED0_NODE, gpios);

int main(void)
{
    int rc;

    if (!gpio_is_ready_dt(&led))
    {
        LOG_ERR("GPIO device is not ready");
        return 0;
    }

    rc = gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE);
    if (rc < 0)
    {
        LOG_ERR("Failed to configure GPIO pin: %d", rc);
        return 0;
    }

    rc = Networking::WiFi::Init();
    if (rc != 0)
    {
        LOG_ERR("Failed to initialize Wi-Fi: %d", rc);
        return rc;
    }

    rc = Networking::Manager::Init();
    if (rc != 0)
    {
        LOG_ERR("Failed to initialize networking manager: %d", rc);
        return rc;
    }

    rc = Kite::HTTP::Server::Init();
    if (rc != 0)
    {
        LOG_ERR("Failed to initialize HTTP server: %d", rc);
        return rc;
    }

    while (true)
    {
        k_sleep(K_MSEC(SLEEP_TIME_MS));
        gpio_pin_toggle_dt(&led);
        LOG_DBG("Main loop is running...");
    }

    return 0;
}
