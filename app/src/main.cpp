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

LOG_MODULE_REGISTER(main, CONFIG_APP_LOG_LEVEL);

#define SLEEP_TIME_MS 5000

int main(void)
{
    int rc;

    struct net_if* net_iface = net_if_get_default();
    if (net_iface == nullptr)
    {
        LOG_ERR("Failed to get default network interface");
        return -ENODEV;
    }

    rc = Networking::WiFi::Init(net_iface);
    if (rc != 0)
    {
        LOG_ERR("Failed to initialize Wi-Fi: %d", rc);
        return rc;
    }

    rc = Networking::Manager::Init(net_iface);
    if (rc != 0)
    {
        LOG_ERR("Failed to initialize networking manager: %d", rc);
        return rc;
    }

    while (true)
    {
        k_sleep(K_MSEC(SLEEP_TIME_MS));
    }

    return 0;
}
