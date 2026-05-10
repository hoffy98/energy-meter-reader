/**
 * @file WiFi.h
 * @author hoffy98
 * @brief 
 * @date 2026-05-01
 */
#pragma once
#include <zephyr/net/net_if.h>
#include <zephyr/net/wifi_mgmt.h>

namespace Networking::WiFi
{

int Init(struct net_if* iface = nullptr);

int GetStatus(struct wifi_iface_status* status);

}