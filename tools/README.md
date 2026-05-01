# Tools

## Zephyr Net Log Backend

Zephyr's `LOG_BACKEND_NET` sends all log output as **RFC 5424 syslog datagrams** over UDP (or TCP) to a remote server.
The backend is inactive at boot and is started automatically once the network is up.

### How it works

```
Boot → WiFi connects → DHCP IP assigned
     → NET_EVENT_L4_CONNECTED fires
     → log_backend_net_start() called automatically
     → socket opened to configured syslog server
     → all LOG_* calls forwarded as syslog datagrams
```

### Kconfig (`prj.conf`)

```properties
CONFIG_LOG_BACKEND_NET=y
CONFIG_LOG_BACKEND_NET_USE_CONNECTION_MANAGER=y   # auto-start when network is up
CONFIG_LOG_BACKEND_NET_SERVER="192.168.1.100:514" # syslog server IP:port
```

`CONFIG_LOG_BACKEND_NET_USE_CONNECTION_MANAGER=y` requires `CONFIG_NET_CONNECTION_MANAGER=y` (already set).
It hooks into `NET_EVENT_L4_CONNECTED` and calls `log_backend_net_start()` automatically — no code changes needed.

To set the server address at runtime instead, call from application code after network is up:

```cpp
#include <zephyr/logging/log_backend_net.h>

log_backend_net_set_addr("192.168.1.100"); // or include port: "192.168.1.100:514"
log_backend_net_start();
```

Use the `tcp://` prefix to switch from UDP to TCP:

```properties
CONFIG_LOG_BACKEND_NET_SERVER="tcp://192.168.1.100:514"
```

---

## Syslog Docker Container

The `docker-compose.yaml` runs a `syslog-ng` container that receives syslog messages and writes them to `syslog/logs/zephyr.log`.

### Commands

```powershell
# Pull images and start in the background
docker compose up -d

# View live log output from the container
docker compose logs -f

# Stop and remove containers (keeps volumes/logs)
docker compose down

# Stop, remove containers AND remove volumes
docker compose down -v
```

Watch the incoming log file in real time:

```powershell
Get-Content .\syslog\logs\zephyr.log -Wait
```

---

## Windows Firewall

Docker on Windows does **not** automatically open firewall ports for LAN access. The rules below allow devices on the local network to reach the syslog server.

### Add rules

Run in an **elevated PowerShell**:

```powershell
New-NetFirewallRule -DisplayName "Syslog UDP 514" -Direction Inbound -Protocol UDP -LocalPort 514 -Action Allow
New-NetFirewallRule -DisplayName "Syslog TCP 514" -Direction Inbound -Protocol TCP -LocalPort 514 -Action Allow
```

### List rules

```powershell
# Show only the rules added above
Get-NetFirewallRule -DisplayName "Syslog*" | Format-Table DisplayName, Enabled, Direction, Action

# Show all inbound allow rules
Get-NetFirewallRule -Direction Inbound -Action Allow | Format-Table DisplayName, Enabled
```

### Remove rules

```powershell
Remove-NetFirewallRule -DisplayName "Syslog UDP 514"
Remove-NetFirewallRule -DisplayName "Syslog TCP 514"
```

> **Note:** Port 514 UDP may already be in use by the Windows Event Log service. If `docker compose up` fails to bind, change the host port in `docker-compose.yaml` to `5514:5514/udp` and update `CONFIG_LOG_BACKEND_NET_SERVER` to `192.168.1.100:5514`.
