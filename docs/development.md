# Building and development

## Toolchain

- Arduino-ESP32 core 3.1.1 or newer.
- ESP32-S3 target configured for 16 MB flash and OPI PSRAM.
- `app3M_fat9M_16MB` partition scheme.

See the root [README](../README.md) for a complete Arduino CLI compile/upload example.

## Source layout

The firmware logic is maintained in `DNS_Guard_SingleFile.ino`; section markers and `#line` directives identify its components. Dashboard sources are `data/AdBlocker.htm` and `data/common.js`. Run `powershell -File extras\embed_web.ps1` after editing either file; it regenerates `webPages.h` and updates the sketch to include it before compiling. The setup and login pages are inline HTML strings in the sketch.

Build outputs are generated under `build/` and are intentionally excluded from version control.

## Recommended validation

1. Never add real Wi-Fi credentials, dashboard passwords, private keys, or local configuration files.
2. Run the web asset generator, then compile for the ESP32-S3 target.
3. Test setup, Wi-Fi recovery, dashboard access, blocklist URL updates, and DNS forwarding on hardware when available.

There is currently no automated hardware test suite. A successful compile does not replace testing on the target board and LAN.
