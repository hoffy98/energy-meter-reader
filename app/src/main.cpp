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
#include <zephyr/net/dhcpv4.h>
#include <zephyr/net/net_event.h>
#include <zephyr/net/net_if.h>
#include <zephyr/net/net_ip.h>
#include <zephyr/net/net_mgmt.h>
#include <zephyr/net/wifi_mgmt.h>

#include "kite/ByteStream.h"
LOG_MODULE_REGISTER(main, LOG_LEVEL_DBG);

#define SLEEP_TIME_MS 5000
#define LED0_NODE DT_ALIAS(led0)

static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED0_NODE, gpios);
static const struct device* wifi_dev = DEVICE_DT_GET(DT_NODELABEL(wifi));

#define WIFI_SSID "FRITZ!Box 5530 SZ"
#define WIFI_PASSWORD "85189068740292223667"

static bool wifi_connected = false;
static struct net_if* wifi_iface;
static struct net_mgmt_event_callback wifi_cb;
static struct net_mgmt_event_callback mgmt_cb;

static void log_wifi_iface_status(void)
{
    struct wifi_iface_status status = { 0 };

    if (net_mgmt(NET_REQUEST_WIFI_IFACE_STATUS, wifi_iface, &status, sizeof(status)) != 0)
    {
        LOG_ERR("Failed to get Wi-Fi iface status");
        return;
    }

    LOG_INF("Wi-Fi iface status:");
    LOG_INF("  State      : %s", wifi_state_txt((enum wifi_iface_state)status.state));
    LOG_INF("  SSID       : %.*s", status.ssid_len, status.ssid);
    LOG_INF("  BSSID      : %02X:%02X:%02X:%02X:%02X:%02X",
            (uint8_t)status.bssid[0], (uint8_t)status.bssid[1],
            (uint8_t)status.bssid[2], (uint8_t)status.bssid[3],
            (uint8_t)status.bssid[4], (uint8_t)status.bssid[5]);
    LOG_INF("  Band       : %s", wifi_band_txt(status.band));
    LOG_INF("  Channel    : %u", status.channel);
    LOG_INF("  Link mode  : %s", wifi_link_mode_txt(status.link_mode));
    LOG_INF("  Security   : %s", wifi_security_txt(status.security));
    LOG_INF("  MFP        : %s", wifi_mfp_txt(status.mfp));
    LOG_INF("  RSSI       : %d dBm", status.rssi);
    LOG_INF("  TX rate    : %.1f Mbps", (double)status.current_phy_tx_rate);
}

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
            wifi_connected = true;
            net_dhcpv4_start(iface);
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
        wifi_connected = false;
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

static void net_mgmt_event_handler(struct net_mgmt_event_callback* cb,
                                   uint64_t mgmt_event,
                                   struct net_if* iface)
{
    ARG_UNUSED(cb);

    switch (mgmt_event)
    {
    case NET_EVENT_IPV4_ADDR_ADD:
        LOG_INF("IPv4 address added to interface %d", net_if_get_by_iface(iface));
        break;

    case NET_EVENT_IPV4_DHCP_BOUND:
    {
        char addr_str[NET_IPV4_ADDR_LEN];
        char mask_str[NET_IPV4_ADDR_LEN];
        char gw_str[NET_IPV4_ADDR_LEN];
        char server_str[NET_IPV4_ADDR_LEN];

        struct net_if_dhcpv4* dhcp = &iface->config.dhcpv4;
        struct in_addr gw          = net_if_ipv4_get_gw(iface);

        net_addr_ntop(AF_INET, &dhcp->requested_ip, addr_str, sizeof(addr_str));
        net_addr_ntop(AF_INET, &dhcp->netmask, mask_str, sizeof(mask_str));
        net_addr_ntop(AF_INET, &gw, gw_str, sizeof(gw_str));
        net_addr_ntop(AF_INET, &dhcp->server_id, server_str, sizeof(server_str));

        LOG_INF("DHCP lease acquired:");
        LOG_INF("  IP address  : %s", addr_str);
        LOG_INF("  Subnet mask : %s", mask_str);
        LOG_INF("  Gateway     : %s", gw_str);
        LOG_INF("  DHCP server : %s", server_str);
        LOG_INF("  Lease time  : %u s", dhcp->lease_time);
        break;
    }

    default:
        break;
    }
}

int main(void)
{
    int rc;

    wifi_iface = net_if_lookup_by_dev(wifi_dev);

    net_mgmt_init_event_callback(&wifi_cb, wifi_mgmt_event_handler,
                                 NET_EVENT_WIFI_CONNECT_RESULT | NET_EVENT_WIFI_DISCONNECT_RESULT);
    net_mgmt_add_event_callback(&wifi_cb);

    net_mgmt_init_event_callback(&mgmt_cb, net_mgmt_event_handler,
                                 NET_EVENT_IPV4_ADDR_ADD | NET_EVENT_IPV4_DHCP_BOUND);
    net_mgmt_add_event_callback(&mgmt_cb);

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
        if (wifi_connected)
        {
            log_wifi_iface_status();
        }

        k_msleep(SLEEP_TIME_MS);
    }
    return 0;
}
