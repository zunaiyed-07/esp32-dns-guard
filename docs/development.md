# Building and development

## Toolchain

- Arduino-ESP32 core 3.1.1 or newer.
- ESP32-S3 target configured for 16 MB flash and OPI PSRAM.
- `app3M_fat9M_16MB` partition scheme.

See the root [README](../README.md) for a complete Arduino CLI compile/upload example.

## Source layout

The project is maintained as one Arduino sketch, `DNS_Guard_SingleFile.ino`. Section markers and `#line` directives identify the amalgamated firmware components. The built-in dashboard is stored as a gzip byte array near the start of the sketch; its ETag must be updated whenever the uncompressed page changes. The setup and login pages are inline HTML strings later in the file.

Build outputs are generated under `build/` and are intentionally excluded from version control.

## Recommended validation

1. Never add real Wi-Fi credentials, dashboard passwords, private keys, or local configuration files.
2. Compile for the ESP32-S3 target and test setup, Wi-Fi recovery, dashboard access, and DNS forwarding on hardware when available.

There is currently no automated hardware test suite. A successful compile does not replace testing on the target board and LAN.
