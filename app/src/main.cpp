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

#include <string>

#include "Devices.h"
#include "MQTT/Client.h"
#include "Networking/Manager.h"
#include "Networking/WiFi.h"
#include "Utils.h"

LOG_MODULE_REGISTER(main, LOG_LEVEL_DBG);

#define SLEEP_TIME_MS 5000


int main(void)
{
    int rc;
    bool rc_bool;

    LOG_INF("Starting application...");

    rc_bool = gpio_is_ready_dt(&led);
    if (!rc_bool)
    {
        LOG_ERR("GPIO device not ready");
        return -ENODEV;
    }

    rc = gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE);
    CHECK_RETURN(rc, "Failed to configure GPIO pin");

    rc = Networking::WiFi::Init();
    CHECK_RETURN(rc, "Failed to initialize Wi-Fi");

    rc = Networking::Manager::Init();
    CHECK_RETURN(rc, "Failed to initialize networking manager");

    rc = Kite::HTTP::Server::Init();
    CHECK_RETURN(rc, "Failed to initialize HTTP server");

    rc = MQTT::Client::SetBroker("192.168.178.53", 1883);
    CHECK_RETURN(rc, "Failed to set MQTT broker");

    rc = MQTT::Client::SetClientId("ZephyrMQTTClient");
    CHECK_RETURN(rc, "Failed to set MQTT client ID");

    rc = MQTT::Client::Init();
    CHECK_RETURN(rc, "Failed to initialize MQTT client");

    while (true)
    {
        gpio_pin_toggle_dt(&led);
        k_msleep(SLEEP_TIME_MS);

        if (MQTT::Client::IsConnected())
        {
            MQTT::Client::Publish("test/topic", "Hello from Zephyr MQTT client!");
        }
    }

    return 0;
}
