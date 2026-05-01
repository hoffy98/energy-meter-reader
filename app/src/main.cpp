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
#include "Http/Server.h"

LOG_MODULE_REGISTER(main, CONFIG_APP_LOG_LEVEL);

#define SLEEP_TIME_MS 5000

int main(void)
{
    int rc;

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

    rc = HTTP::Server::Init();
    if (rc != 0)
    {
        LOG_ERR("Failed to initialize HTTP server: %d", rc);
        return rc;
    }

    while (true)
    {
        k_sleep(K_MSEC(SLEEP_TIME_MS));
    }

    return 0;
}
