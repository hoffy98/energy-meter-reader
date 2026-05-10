/**
 * @file WiFi.cpp
 * @author hoffy98
 * @brief
 * @date 2026-05-01
 */
#include "WiFi.h"

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/net/net_event.h>
#include <zephyr/net/net_mgmt.h>

#include <cerrno>

LOG_MODULE_REGISTER(networking_wifi, CONFIG_NETWORKING_LOG_LEVEL);

namespace Networking::WiFi
{

/* === Static Variables === */
static struct net_if* wifi_iface              = nullptr;
static struct net_mgmt_event_callback wifi_cb = { 0 };
struct wifi_connect_req_params wifi_params    = { 0 };
static bool wifi_connected                    = false;

/* === Work Items === */
static struct k_work_delayable reconnect_work;

static void reconnect_work_handler(struct k_work* work)
{
    ARG_UNUSED(work);
    if (wifi_connected)
    {
        return;
    }
    LOG_INF("Triggering Wi-Fi reconnect...");
    net_mgmt(NET_REQUEST_WIFI_CONNECT, wifi_iface, &wifi_params, sizeof(wifi_params));
}

/* === Static Functions === */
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

static void trigger_wifi_reconnect(uint32_t delay_ms = 0)
{
    if (wifi_connected)
    {
        LOG_WRN("Wi-Fi is already connected, cannot trigger reconnect");
        return;
    }

    k_work_reschedule(&reconnect_work, K_MSEC(delay_ms));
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
            log_wifi_iface_status();
            break;
        case WIFI_STATUS_CONN_FAIL:
            LOG_ERR("Wi-Fi connection failed: generic failure");
            trigger_wifi_reconnect(100);
            break;
        case WIFI_STATUS_CONN_WRONG_PASSWORD:
            LOG_ERR("Wi-Fi connection failed: wrong password");
            break;
        case WIFI_STATUS_CONN_TIMEOUT:
            LOG_ERR("Wi-Fi connection failed: timeout");
            trigger_wifi_reconnect(100);
            break;
        case WIFI_STATUS_CONN_AP_NOT_FOUND:
            LOG_ERR("Wi-Fi connection failed: AP not found");
            break;
        default:
            // LOG_ERR("Wi-Fi connection failed: unknown status %d", conn_status);
            trigger_wifi_reconnect(100);
        }
        break;
    }

    case NET_EVENT_WIFI_DISCONNECT_RESULT:
    {
        wifi_connected = false;
        trigger_wifi_reconnect(100);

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

/* === Public Functions === */
int Init(struct net_if* iface)
{
    static bool initialized = false;
    if (initialized)
    {
        LOG_WRN("Wi-Fi already initialized");
        return 0;
    }

    if (iface == nullptr)
    {
        iface = net_if_get_default();
    }

    if (iface == nullptr)
    {
        LOG_ERR("Wi-Fi iface is null");
        return -EINVAL;
    }

    wifi_iface = iface;

    k_work_init_delayable(&reconnect_work, reconnect_work_handler);

    int rc = net_if_up(wifi_iface);
    if (rc != 0 && rc != -EALREADY)
    {
        LOG_ERR("Failed to bring up Wi-Fi interface: %d", rc);
        return rc;
    }

    net_mgmt_init_event_callback(&wifi_cb, wifi_mgmt_event_handler,
                                 NET_EVENT_WIFI_CONNECT_RESULT | NET_EVENT_WIFI_DISCONNECT_RESULT);
    net_mgmt_add_event_callback(&wifi_cb);

    const uint8_t* ssid = reinterpret_cast<const uint8_t*>(CONFIG_NETWORKING_WIFI_SSID);
    size_t ssid_length = strlen(CONFIG_NETWORKING_WIFI_SSID);

    const uint8_t* psk = reinterpret_cast<const uint8_t*>(CONFIG_NETWORKING_WIFI_PASSWORD);
    size_t psk_length = strlen(CONFIG_NETWORKING_WIFI_PASSWORD);

    wifi_params.ssid        = ssid;
    wifi_params.ssid_length = ssid_length;
    wifi_params.psk         = psk;
    wifi_params.psk_length  = psk_length;
    wifi_params.channel     = WIFI_CHANNEL_ANY;
    wifi_params.security    = WIFI_SECURITY_TYPE_PSK;
    wifi_params.band        = WIFI_FREQ_BAND_2_4_GHZ;
    wifi_params.mfp         = WIFI_MFP_OPTIONAL;

    net_mgmt(NET_REQUEST_WIFI_CONNECT, wifi_iface, &wifi_params, sizeof(wifi_params));

    initialized = true;
    return 0;
}

int GetStatus(struct wifi_iface_status* status)
{
    if (status == nullptr)
    {
        return -EINVAL;
    }
    int rc = net_mgmt(NET_REQUEST_WIFI_IFACE_STATUS, wifi_iface, status, sizeof(*status));
    if (rc != 0)
    {
        LOG_ERR("Failed to get Wi-Fi iface status: %d", rc);
        return rc;
    }
    return 0;
}

} // namespace Networking::WiFi