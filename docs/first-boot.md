# First boot and network setup

## Provision the ESP32

The sketch starts a Wi-Fi setup/fallback access point when it has no usable station connection. On a fresh configuration, the access-point name is generated from the device name and chip ID. Check Serial Monitor at 115200 baud for the actual SSID and startup messages.

If no fallback AP password has been set, the setup AP can be open. It is intended for setup only; configure an AP password in the wizard before relying on fallback access later.

Connect to the setup AP and browse to:

```text
http://192.168.4.1
```

The wizard can configure:

- Wi-Fi SSID and password.
- Primary and secondary upstream DNS servers (defaults: `1.1.1.1` and `1.0.0.1`).
- Time zone (Bangladesh Standard Time, UTC+06:00, is the default).
- Optional static IP, gateway, and subnet mask.
- Optional dashboard username/password and fallback hotspot password.

The device saves settings and restarts. If it cannot join the selected Wi-Fi network, reconnect to its fallback AP and review the credentials.

## Open the dashboard

Use `http://adguard.local` from a client on the same local network if that client supports mDNS. Some networks filter multicast DNS; use the ESP32's LAN IP in that case. Reserve the device address in the router so it does not change.

The dashboard login page is enabled only when both dashboard username and password have been configured. Existing HTTP Basic Authentication clients remain supported.

## Route client DNS through the ESP32

In the router's DHCP/LAN settings, set the DNS server address to the ESP32's reserved LAN IP. If the router cannot advertise a custom DNS server, configure the address manually on each client.

The upstream DNS settings in the ESP32 dashboard are different: they are the resolvers the ESP32 itself uses for queries that are not blocked.

Some clients may keep using another resolver through encrypted DNS, a VPN, mobile-data fallback, or IPv6 configuration. Those clients may need separate settings before their queries reach the ESP32.

## Time

The default time zone is Bangladesh Standard Time (UTC+06:00). The firmware synchronizes its clock with NTP when the network is available. If TLS blocklist downloads are enabled, a valid clock is required to verify server certificates.

The dashboard and firmware status timestamps use 24-hour format. If the clock does not synchronize, check Wi-Fi connectivity, upstream DNS settings, and access to the configured NTP server.
