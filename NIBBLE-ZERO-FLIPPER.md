# Nibble Zero Flipper companion build (Meshcore Zero radio side)

Branch nibble-zero-flipper is based on upstream MeshCore tag companion-v1.19.0
(commit a2921870ce519bc05db29e1a8aa6d717ba19624c, https://github.com/meshcore-dev/MeshCore).
It adds a Bluetooth companion build for the Retia Nibble Zero (Waveshare ESP32-S3-Zero +
Seeed Wio-SX1262) that also speaks the companion protocol over the Flipper Zero header UART.

## Build

    pio run -e nibble_zero_connect_companion_radio_ble_flipper_

The merged image for a fresh flash is written to
.pio/build/nibble_zero_connect_companion_radio_ble_flipper_/firmware-merged.bin
(merge-bin.py registers the mergebin target). To merge explicitly:
pio run -t mergebin -e nibble_zero_connect_companion_radio_ble_flipper_

## GitHub Actions (no local PlatformIO)

Workflow: `.github/workflows/build-nibble-zero-flipper.yml`

- Runs on pushes to `nibble-zero-flipper`, on PRs into that branch (path-filtered), and via **Actions → Build Nibble Zero Flipper Companion → Run workflow**.
- Artifact name: `nibble-zero-flipper-companion` (zip includes `firmware-merged.bin` and clearly named `nibble-zero-flipper-companion-merged.bin`).

### Releases (easiest download)

Preferred: **Releases** on this fork — grab `nibble-zero-flipper-companion-merged.bin` without unpacking an Actions zip.

A Release is published when:
- someone pushes/merges to `nibble-zero-flipper` (updates rolling tag **`meshcore-zero-latest`**), or
- **Actions → Build Nibble Zero Flipper Companion → Run workflow** with **Publish a GitHub Release** checked (default; optional custom tag, else auto `meshcore-zero-YYYYMMDD-<sha>`), or
- a version tag matching `meshcore-zero-v*` / `nibble-zero-flipper-v*` is pushed.

PR builds upload an artifact only (no Release). Flash **nibble-zero-flipper-companion-merged.bin** for a fresh board.

## Host battery (Flipper → radio OLED)

Nibble has no `PIN_VBAT_READ`, so the companion OLED would show empty if it only used the
board ADC. Flipper pushes its battery over UART; the radio displays that value and does not
invent a percentage.

| | |
|---|---|
| Command | `CMD_SET_HOST_BATTERY` **68 (0x44)** |
| Payload | `0x44`, percent `0–100`; optional millivolts as uint16 LE |
| Response | `OK` (0x00) or `ERR` |
| Freshness | Last host value is used for **90 seconds**; then UI falls back to board ADC |

Framing is the normal companion serial frame (`<` + length LE16 + payload). Flipper should send
periodically (about every 15–30s) and again after reconnect. Auto-shutdown still uses the board
ADC only, never the host percent.

## Bluetooth PIN

The env keeps -D BLE_PIN_CODE=123456, MeshCore's default. The companion code only starts the
Bluetooth interface when BLE_PIN_CODE is defined, so the line can't simply be removed. With a
display and the default 123456, the firmware picks a random PIN each session. Set your own
6-digit PIN before building if you want a fixed one.

## Wiring (Nibble Zero to Flipper Zero header)

- Power: Flipper pin 1 (5V), after the Flipper app turns GPIO 5V on. Don't power the Nibble from
  Flipper 5V and its own USB port at the same time.
- Serial, 115200 8N1: Nibble GPIO43 (TX) to Flipper pin 14 (RX); Nibble GPIO44 (RX) from Flipper pin 13 (TX).
  The env sets SERIAL_TX=43 and SERIAL_RX=44.
- Leave jumpers J1, J2 and J3 open on a prebuilt kit.
- The GPIO1 user button uses its internal pull-up so a floating pin can't trigger CLI rescue at boot.

## Changes from companion-v1.19.0

- variants/nibble_zero_connect/platformio.ini: adds the nibble_zero_connect_companion_radio_ble_flipper_ env.
- variants/nibble_zero_connect/target.cpp: enables the GPIO1 button pull-up.
- examples/companion_radio/MyMesh.cpp, MyMesh.h: CMD_PEEK_RECENT (67) returns copies of the last 12 texts without draining the phone's offline queue.
- examples/companion_radio/MyMesh.cpp: CMD_SET_HOST_BATTERY (68) stores Flipper/host battery % for the OLED.
- src/helpers/HostBatteryState.{h,cpp}: freshness window for host battery (90s).
- src/helpers/ui/companion-new/UITask.cpp: OLED prefers fresh host %; expires when updates stop.
- src/helpers/BaseSerialInterface.h, src/helpers/MultiSerialInterface.h: writeFrameToSender() replies only on the interface (BLE or UART) that sent the request.
- examples/companion_radio/main.cpp, src/helpers/ui/companion-new/UITask.cpp: optional BOOT_TITLE boot screen.
