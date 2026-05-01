/**
 * @file Manager.cpp
 * @author hoffy98
 * @brief
 * @date 2026-05-01
 */
#include "Manager.h"

#include <zephyr/logging/log.h>
#include <zephyr/net/dhcpv4.h>
#include <zephyr/net/net_event.h>
#include <zephyr/net/net_ip.h>
#include <zephyr/net/net_mgmt.h>

#include <cerrno>

LOG_MODULE_REGISTER(networking_manager, CONFIG_NETWORKING_LOG_LEVEL);

namespace Networking::Manager
{

/* === Static Variables === */
static struct net_if* net_iface = nullptr;
static struct net_mgmt_event_callback mgmt_cb;

/* === Static Functions === */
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

static int setup_static_ip()
{
    struct in_addr addr;
    struct in_addr netmask;
    struct in_addr gateway;

    if (net_addr_pton(AF_INET, CONFIG_NETWORKING_STATIC_IPV4_ADDRESS, &addr) != 0)
    {
        LOG_ERR("Invalid static IP address: %s", CONFIG_NETWORKING_STATIC_IPV4_ADDRESS);
        return -EINVAL;
    }

    if (net_addr_pton(AF_INET, CONFIG_NETWORKING_STATIC_IPV4_NETMASK, &netmask) != 0)
    {
        LOG_ERR("Invalid static IP netmask: %s", CONFIG_NETWORKING_STATIC_IPV4_NETMASK);
        return -EINVAL;
    }

    if (net_addr_pton(AF_INET, CONFIG_NETWORKING_STATIC_IPV4_GATEWAY, &gateway) != 0)
    {
        LOG_ERR("Invalid static IP gateway: %s", CONFIG_NETWORKING_STATIC_IPV4_GATEWAY);
        return -EINVAL;
    }

    net_if_ipv4_addr_add(net_iface, &addr, NET_ADDR_MANUAL, 0);
    net_if_ipv4_set_netmask_by_addr(net_iface, &addr, &netmask);
    net_if_ipv4_set_gw(net_iface, &gateway);

    LOG_INF("Static IP configuration applied:");
    LOG_INF("  IP address  : %s", CONFIG_NETWORKING_STATIC_IPV4_ADDRESS);
    LOG_INF("  Subnet mask : %s", CONFIG_NETWORKING_STATIC_IPV4_NETMASK);
    LOG_INF("  Gateway     : %s", CONFIG_NETWORKING_STATIC_IPV4_GATEWAY);

    return 0;
}

/* === Public Functions === */
int Init(struct net_if* iface)
{
    static bool initialized = false;
    if (initialized)
    {
        LOG_WRN("Networking manager already initialized");
        return 0;
    }

    if (iface == nullptr)
    {
        iface = net_if_get_default();
    }

    if (iface == nullptr)
    {
        LOG_ERR("Network iface is null");
        return -EINVAL;
    }

    net_iface = iface;

    int rc = net_if_up(net_iface);
    if (rc != 0 && rc != -EALREADY)
    {
        LOG_ERR("Failed to bring up network interface: %d", rc);
        return rc;
    }

    net_mgmt_init_event_callback(&mgmt_cb, net_mgmt_event_handler,
                                 NET_EVENT_IPV4_ADDR_ADD | NET_EVENT_IPV4_DHCP_BOUND);
    net_mgmt_add_event_callback(&mgmt_cb);

    if (IS_ENABLED(CONFIG_NETWORKING_DHCPV4))
    {
        LOG_INF("Starting DHCPv4 client");
        net_dhcpv4_start(net_iface);
    }

    if (IS_ENABLED(CONFIG_NETWORKING_STATIC_IP))
    {
        LOG_INF("Using static IP configuration");
        setup_static_ip();
    }

    initialized = true;
    return 0;
}

} // namespace Networking::Manager