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
#include <zephyr/net/net_event.h>
#include <zephyr/net/net_if.h>
#include <zephyr/net/net_mgmt.h>
#include <zephyr/net/wifi_mgmt.h>

#include "kite/ByteStream.h"
LOG_MODULE_REGISTER(main, LOG_LEVEL_DBG);

#define SLEEP_TIME_MS 1000
#define LED0_NODE DT_ALIAS(led0)

static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED0_NODE, gpios);
static const struct device* wifi_dev = DEVICE_DT_GET(DT_NODELABEL(wifi));

#define WIFI_SSID "SSID"
#define WIFI_PASSWORD "PASSWORD"

static struct net_mgmt_event_callback wifi_cb;
// static struct net_mgmt_event_callback mgmt_cb;
// static struct net_mgmt_event_callback if_mgmt_cb;

static void wifi_mgmt_event_handler(struct net_mgmt_event_callback* cb,
                                    uint64_t mgmt_event,
                                    struct net_if* iface)
{
    ARG_UNUSED(iface);

    switch (mgmt_event)
    {
    case NET_EVENT_WIFI_CONNECT_RESULT:
    {
        const struct wifi_status* status  = (const struct wifi_status*)cb->info;
        enum wifi_conn_status conn_status = status->conn_status;
        switch (conn_status)
        {
        case WIFI_STATUS_CONN_SUCCESS:
            LOG_INF("Wi-Fi connected successfully");
            break;
        case WIFI_STATUS_CONN_FAIL:
            LOG_ERR("Wi-Fi connection failed: generic failure");
            break;
        case WIFI_STATUS_CONN_WRONG_PASSWORD:
            LOG_ERR("Wi-Fi connection failed: wrong password");
            break;
        case WIFI_STATUS_CONN_TIMEOUT:
            LOG_ERR("Wi-Fi connection failed: timeout");
            break;
        case WIFI_STATUS_CONN_AP_NOT_FOUND:
            LOG_ERR("Wi-Fi connection failed: AP not found");
            break;
        default:
            LOG_ERR("Wi-Fi connection failed: unknown status %d", conn_status);
        }
        break;
    }

    case NET_EVENT_WIFI_DISCONNECT_RESULT:
    {
        const struct wifi_status* disconn_status = (const struct wifi_status*)cb->info;
        enum wifi_disconn_reason reason = disconn_status->disconn_reason;
        switch (reason)
        {
        case WIFI_REASON_DISCONN_SUCCESS:
            LOG_INF("Wi-Fi disconnected successfully");
            break;
        case WIFI_REASON_DISCONN_UNSPECIFIED:
            LOG_ERR("Wi-Fi disconnection failed: unspecified reason");
            break;
        case WIFI_REASON_DISCONN_USER_REQUEST:
            LOG_INF("Wi-Fi disconnected by user request");
            break;
        case WIFI_REASON_DISCONN_AP_LEAVING:
            LOG_INF("Wi-Fi disconnected: AP is leaving");
            break;
        case WIFI_REASON_DISCONN_INACTIVITY:
            LOG_INF("Wi-Fi disconnected due to inactivity");
            break;
        default:
            LOG_ERR("Wi-Fi disconnection failed: unknown reason %d", reason);
        }
        break;
    }

    default:
        LOG_DBG("Received unknown Wi-Fi event: %llu", mgmt_event);
        break;
    }
}

int main(void)
{
    int rc;

    struct net_if* wifi_iface = net_if_lookup_by_dev(wifi_dev);

    net_mgmt_init_event_callback(&wifi_cb, wifi_mgmt_event_handler,
                                 NET_EVENT_WIFI_CONNECT_RESULT | NET_EVENT_WIFI_DISCONNECT_RESULT);

    net_mgmt_add_event_callback(&wifi_cb);

    struct wifi_connect_req_params wifi_params = { 0 };

    wifi_params.ssid        = reinterpret_cast<const uint8_t*>(WIFI_SSID);
    wifi_params.ssid_length = strlen(WIFI_SSID);
    wifi_params.psk         = reinterpret_cast<const uint8_t*>(WIFI_PASSWORD);
    wifi_params.psk_length  = strlen(WIFI_PASSWORD);
    wifi_params.channel     = WIFI_CHANNEL_ANY;
    wifi_params.security    = WIFI_SECURITY_TYPE_PSK;
    wifi_params.band        = WIFI_FREQ_BAND_2_4_GHZ;
    wifi_params.mfp         = WIFI_MFP_OPTIONAL;

    net_mgmt(NET_REQUEST_WIFI_CONNECT, wifi_iface, &wifi_params, sizeof(wifi_params));

    while (true)
    {
        k_msleep(SLEEP_TIME_MS);
    }
    return 0;
}
