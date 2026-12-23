# ESP32 DNS Guard

A Wi-Fi-only DNS sinkhole for the ESP32-S3. It forwards allowed DNS queries to configurable upstream resolvers and blocks domains found in its blocklists. The management dashboard, first-boot setup wizard, and login page are embedded in the firmware.

> This project is derived from [s60sc/ESP32_AdBlocker](https://github.com/s60sc/ESP32_AdBlocker), which is licensed under the GNU Affero General Public License v3.0. This repository retains that license. It is an independent project and is not affiliated with AdGuard Software Ltd.

## Features

- DNS forwarding and domain blocking on port 53.
- Configurable upstream DNS servers and blocklist sources, with custom block and allow entries.
- PSRAM-backed blocklist storage, optional flash snapshots, query statistics, and recent-client status.
- Embedded, responsive web dashboard with a first-boot Wi-Fi wizard and optional password-protected sign-in.
- Wi-Fi station mode with a setup/fallback access point.
- Local dashboard address `http://adguard.local` on clients that support mDNS.
- Bangladesh time (UTC+06:00) by default; device timestamps use 24-hour time.

## Hardware and software

- **Target:** ESP32-S3 with 16 MB flash and 8 MB OPI PSRAM (N16R8).
- **Arduino core:** Arduino-ESP32 3.1.1 or newer. The current firmware has been built with core 3.3.12.
- **Network:** 2.4 GHz Wi-Fi. Ethernet is not used.
- **Partitioning:** 16 MB flash with the `app3M_fat9M_16MB` partition scheme.

The firmware uses the ESP32 Arduino core libraries for Wi-Fi, mDNS, storage, and firmware updates. The web pages are compiled into the sketch; no separate web-data upload is needed.

## Build and upload

Install the ESP32 Arduino core, then compile from the project directory with Arduino CLI:

```powershell
arduino-cli core update-index
arduino-cli core install esp32:esp32

$FQBN = "esp32:esp32:esp32s3:UploadSpeed=115200,USBMode=hwcdc,CDCOnBoot=cdc,MSCOnBoot=default,DFUOnBoot=default,UploadMode=default,CPUFreq=240,FlashMode=qio,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,DebugLevel=none,PSRAM=opi,LoopCore=1,EventsCore=1,EraseFlash=all,JTAGAdapter=default,ZigbeeMode=default"
powershell -ExecutionPolicy Bypass -File extras\embed_web.ps1
arduino-cli compile --fqbn $FQBN .
arduino-cli upload --fqbn $FQBN --port COM5 .
```

Replace `COM5` with the serial port for your board. In Arduino IDE, select the ESP32-S3 target, 16 MB flash, OPI PSRAM, and the `app3M_fat9M_16MB` partition scheme.

## First-time setup

1. Flash the sketch and open Serial Monitor at **115200 baud**.
2. Connect your phone or computer to the setup access point. Its SSID is printed during startup; on a fresh install it is based on the device name. The initial setup AP may be open if no AP password has been configured.
3. Open `http://192.168.4.1` and enter your Wi-Fi network, upstream DNS servers, and desired settings.
4. After the device restarts and joins Wi-Fi, open `http://adguard.local` or use the device's IP address.
5. To use the blocker for other devices, configure your router's DHCP/DNS settings—or each client—to use the ESP32's LAN IP as its DNS server. Reserve a stable IP for the ESP32 in your router.

The upstream DNS fields are where the ESP32 forwards allowed queries. They are separate from the DNS address clients should use (the ESP32's IP).

## Documentation

- [First boot and network setup](docs/first-boot.md)
- [DNS and firmware architecture](docs/architecture.md)
- [Building and development](docs/development.md)

## Security notes

- Set a strong dashboard password and fallback-AP password before relying on the device on a shared network.
- `adguard.local` uses local multicast DNS; it is not an Internet domain and requires client/router mDNS support. Use the ESP32's IP if name resolution is unavailable.
- Clients using their own encrypted DNS (DoH/DoT), VPN DNS, or another resolver can bypass a router's DNS setting.
- Do not commit router credentials, passwords, local configuration files, or firmware build artifacts.

## License and attribution

Licensed under the [GNU Affero General Public License v3.0](LICENSE). Review the license before redistributing modified versions or offering the software as a network service.
