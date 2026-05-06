/**
 * @file main.cpp
 * @author hoffy98
 * @brief
 * @date 2026-04-29
 */
#include <Kite/HTTP/Server.h>
#include <stdio.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/net/mqtt.h>

#include "Devices.h"
#include "Networking/Manager.h"
#include "Networking/WiFi.h"
#include "Utils.h"

LOG_MODULE_REGISTER(main, CONFIG_APP_LOG_LEVEL);

#define SLEEP_TIME_MS 5000

int main(void)
{
    CHECK_RETURN(0, "Starting application");

    CHECK_RETURN(gpio_is_ready_dt(&led), "GPIO device is not ready");
    CHECK_RETURN(gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE), "Failed to configure GPIO pin");

    CHECK_RETURN(Networking::WiFi::Init(), "Failed to initialize Wi-Fi");
    CHECK_RETURN(Networking::Manager::Init(), "Failed to initialize networking manager");
    CHECK_RETURN(Kite::HTTP::Server::Init(), "Failed to initialize HTTP server");

    while (true)
    {
        k_sleep(K_MSEC(SLEEP_TIME_MS));
        gpio_pin_toggle_dt(&led);
        LOG_DBG("Main loop is running...");
    }

    return 0;
}
