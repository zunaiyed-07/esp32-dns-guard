# DNS and firmware architecture

## Request path

1. LAN clients send DNS queries to the ESP32 on UDP port 53.
2. The firmware checks the in-memory blocklist and custom block/allow entries.
3. A blocked domain receives a sinkhole response; an allowed domain is forwarded to the configured upstream DNS resolver.
4. Query counters and recent-client data are made available to the local dashboard.

The ESP32 uses Wi-Fi station mode for the normal LAN connection and can start a setup/fallback access point when needed. Ethernet configuration is disabled; the runtime network mode is forced to Wi-Fi.

## Blocklist lifecycle

The primary list defaults to the StevenBlack hosts list. Additional lists can be configured from the dashboard. The firmware processes the list into a sorted, memory-efficient representation in PSRAM, applies custom rules, and can save a flash snapshot for faster recovery on restart.

DNS answering is kept separate from background blocklist downloads so the device continues responding while a list is refreshed. During parts of a full rebuild, queries may temporarily be forwarded without block filtering. HTTPS certificate verification depends on successful time synchronization.

Custom domain rules block the exact domain and its subdomains. A custom entry without a dot is treated as a case-insensitive substring keyword instead; for example, `tiktok` matches `tiktok.com`, `www.tiktok.com`, and `tiktokcdn.com`. This broad mode can also block unrelated names containing the keyword. Use a full domain name when only that domain and its subdomains should be blocked.

The runtime blocklist is stored in PSRAM; flash storage is used for an optional snapshot, not as extra live lookup capacity. `maxDomains` reserves one 32-bit pointer per configured entry, so increasing it can reduce the PSRAM left for domain strings. The default 200,000-entry limit is already configurable up to 1,000,000; only raise it if logs report that the domain-count limit was reached. A small remaining-free PSRAM figure can be expected because the firmware allocates the available PSRAM arena to the blocklist.

## Web interface

The main dashboard HTML and JavaScript are gzip-compressed and embedded in the firmware. The first-boot wizard, login page, and maintenance pages are inline in the sketch. There is no separate web asset upload step.

The management server is local to the device. mDNS advertises the host name `adguard`, making `adguard.local` available on networks and clients that support mDNS.

## Configuration and persistence

Network and application settings are represented by the firmware configuration system. Password values are stored separately in ESP32 NVS/Preferences and are masked in status output. The dashboard can configure upstream resolvers, blocklists, authentication, and selected network settings.

Bangladesh time is represented by the POSIX time-zone string `UTC-6`; POSIX time-zone offsets have the opposite sign from the familiar UTC offset notation.
