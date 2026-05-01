/**
 * @file Manager.h
 * @author hoffy98
 * @brief 
 * @date 2026-05-01
 */
#pragma once
#include <zephyr/net/net_if.h>

namespace Networking::Manager
{

int Init(struct net_if* iface = nullptr);

}