/**
 * @file main.cpp
 * @author hoffy98
 * @brief
 * @date 2026-04-29
 */
#include <Kite/HTTP/Server.h>
#include <Kite/MQTT/Client.h>
#include <Kite/Serial/UartAsync.h>
#include <stdio.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <string>

#include "Devices.h"
#include "MQTT/ProcessSml.h"
#include "MQTT/Publisher.h"
#include "MQTT/Topics.h"
#include "Networking/Manager.h"
#include "Networking/WiFi.h"
#include "Utils.h"

LOG_MODULE_REGISTER(main, LOG_LEVEL_DBG);

#define SLEEP_TIME_MS 5000
#define MQTT_BROKER_HOST "192.168.178.53"
#define MQTT_BROKER_PORT 1883

Kite::Serial::UartAsync uart(uart_device);

void UartRxCallback(const Kite::ByteStream& data)
{
    LOG_DBG("Received UART data (%u bytes)", static_cast<unsigned>(data.GetWritePos()));
    MQTT::Publisher::Feed(MQTT_TOPIC_DEVICE_STATUS, data, MQTT_QOS_0_AT_MOST_ONCE,
                          false, MQTT::ProcessSmlToDeviceStatus);
}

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

    rc = Kite::MQTT::Client::SetBroker(MQTT_BROKER_HOST, MQTT_BROKER_PORT);
    CHECK_RETURN(rc, "Failed to set MQTT broker");

    rc = Kite::MQTT::Client::SetClientId("energy_meter_" METER_ID);
    CHECK_RETURN(rc, "Failed to set MQTT client ID");

    rc = Kite::MQTT::Client::Init();
    CHECK_RETURN(rc, "Failed to initialize MQTT client");

    rc = Kite::MQTT::Client::SetLastWill(
        MQTT_TOPIC_DEVICE_AVAILABILITY, reinterpret_cast<const uint8_t*>("offline"),
        strlen("offline"), MQTT_QOS_0_AT_MOST_ONCE, true);

    CHECK_RETURN(rc, "Failed to set MQTT last will");

    rc = MQTT::Publisher::Init();
    CHECK_RETURN(rc, "Failed to initialize MQTT publisher");

    rc = MQTT::Publisher::Feed(MQTT_TOPIC_HOME_ASSISTANT_DISCOVERY_IMPORT,
                               MQTT_TOPIC_HOME_ASSISTANT_DISCOVERY_IMPORT_PAYLOAD,
                               MQTT_QOS_0_AT_MOST_ONCE, true);
    CHECK_RETURN(rc, "Failed to publish Home Assistant discovery message for import sensor");

    rc = MQTT::Publisher::Feed(MQTT_TOPIC_HOME_ASSISTANT_DISCOVERY_EXPORT,
                               MQTT_TOPIC_HOME_ASSISTANT_DISCOVERY_EXPORT_PAYLOAD,
                               MQTT_QOS_0_AT_MOST_ONCE, true);
    CHECK_RETURN(rc, "Failed to publish Home Assistant discovery message for export sensor");

    uart.SetConfig({ .baudrate  = 9600,
                     .parity    = UART_CFG_PARITY_NONE,
                     .stop_bits = UART_CFG_STOP_BITS_1,
                     .data_bits = UART_CFG_DATA_BITS_8,
                     .flow_ctrl = UART_CFG_FLOW_CTRL_NONE });
    uart.StartRx();
    uart.SetRxCallback(UartRxCallback);

    while (true)
    {
        k_msleep(SLEEP_TIME_MS);
        gpio_pin_toggle_dt(&led);

        struct wifi_iface_status status;
        rc = Networking::WiFi::GetStatus(&status);
        if (rc != 0)
            continue;

        char wifiRssiStr[32];
        snprintf(wifiRssiStr, sizeof(wifiRssiStr), "{\"wifi_rssi_dbm\": %d}",
                 status.rssi);
        MQTT::Publisher::Feed(MQTT_TOPIC_DEVICE_DIAGNOSTIC, wifiRssiStr);
        MQTT::Publisher::Feed(MQTT_TOPIC_DEVICE_AVAILABILITY, "online",
                              MQTT_QOS_0_AT_MOST_ONCE, true);
    }

    return 0;
}
