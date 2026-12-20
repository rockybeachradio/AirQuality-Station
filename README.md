# AirQuality Station (ESP32-C6 + SEN55 + Waveshare 4.2" E-Ink)

ESPHome configuration for an air quality station built on an **ESP32-C6** (ESP-IDF), a **Sensirion SEN55** environmental sensor, and a **Waveshare 4.2" V2 E-Paper display**, featuring 24-hour history graphs, a touch button, a built-in WebUI, Home Assistant integration, and configurable HTTP OTA updates.

## Features

- **SEN55 Sensor (I²C):** Temperature (with WebUI-configurable offset), relative humidity, VOC index, NOx index, and particulate matter (PM1.0, PM2.5, PM4.0, PM10).
- **24-Hour History Graphs (No Auto-Reboot):** All 8 sensor channels are kept in RAM for 24 hours and rendered directly on the e-ink screen without any periodic reboot workaround.
- **Stable E-Ink Refresh (24h Freeze Fix):**
  - Single automatic refresh path via `interval: 60s` using `mode: single` (no overlapping or stacked refreshes from sensor `on_value` or SNTP triggers).
  - Automatically pauses the 60s interval during OTA updates and while the temporary device info page is displayed.
  - Configurable full-refresh cadence (defaults to every 30 partial updates).
- **WebUI & Home Assistant:** Built-in ESPHome Web Server (v3, Digest auth), Home Assistant Native API (`reboot_timeout: 0s`), and mDNS (`airquality-station.local`).
- **HTTP Auto-Update with WebUI-Configurable URL:**
  - Automatically checks `manifest.json` every 6 hours.
  - Installation is triggered manually from the WebUI or Home Assistant so 24-hour RAM graph history is never wiped unexpectedly.

## Hardware & Pinout (ESP32-C6)

| Component | Bus / Function | ESP32-C6 GPIO |
|---|---|---|
| **SEN55** | I²C SDA / SCL | GPIO6 / GPIO7 (address `0x69`) |
| **Waveshare 4.2" V2** | SPI CLK / MOSI (DIN) | GPIO18 / GPIO19 |
| **Waveshare 4.2" V2** | CS / DC / RESET / BUSY | GPIO5 / GPIO16 / GPIO4 / GPIO10 |
| **Touch Button** | Digital Input (15s device info page) | GPIO3 |

## Setup & Flashing

1. **Clone the repository:**
   ```bash
   git clone https://github.com/rockybeachradio/AirQuality-Station.git
   cd AirQuality-Station
   ```

2. **Configure `secrets.yaml` locally:**
   The committed `secrets.yaml` contains placeholder values only and **no real credentials**. Replace them with your own Wi-Fi SSID/password, API encryption key (`openssl rand -base64 32`), OTA password, fallback hotspot credentials, and WebUI login.

   > **Tip:** Prevent accidentally committing your real credentials later by marking `secrets.yaml` locally:
   > ```bash
   > git update-index --skip-worktree secrets.yaml
   > ```

3. **Compile & flash (ESPHome Device Builder or CLI):**
   ```bash
   esphome run airquality-station.yaml
   ```
   Verified with **ESPHome 2026.12.1** (ESP-IDF 6.1.1).

## WebUI Auto-Update (Configurable URL)

Under **Device settings** in the WebUI:

- **`Firmware Update URL`**: URL pointing to `manifest.json` (default: `https://github.com/rockybeachradio/AirQuality-Station/releases/latest/download/manifest.json`). Changes persist in NVS flash and apply immediately via `set_source_url`.
- **`Check for Update`**: Triggers an immediate update check in addition to the automatic 6-hour schedule.
- **`Firmware Update`**: Displays the current and available versions and installs the update on click.

### Note on Private GitHub Repositories

Because this repository is **private**, the ESP32 cannot fetch GitHub release assets without authentication:

- **Local HTTP/HTTPS server (recommended for LAN-only setups):** Host `manifest.json` and `firmware.ota.bin` on an internal web server (e.g., Nginx or Caddy on Proxmox/NAS) and set **`Firmware Update URL`** in the WebUI to e.g. `http://192.168.x.x/airquality/manifest.json`. Because `manifest.json` uses a relative `"path": "firmware.ota.bin"`, the firmware is loaded from the same directory.
- **Public releases:** If you make the repository public later, the default GitHub Releases URL works out of the box.

### `manifest.json` Format

```json
{
  "name": "AirQuality Station",
  "version": "1.2.0",
  "builds": [
    {
      "chipFamily": "ESP32-C6",
      "ota": {
        "path": "firmware.ota.bin",
        "md5": "<32-char-md5-hash>",
        "summary": "Short release summary"
      }
    }
  ]
}
```

## Additional WebUI Settings

- **`Temperature offset (°C)`**: Live fine-tuning offset applied to the SEN55 temperature reading (in addition to static hardware compensation).
- **`Full screen refresh every`**: Number of partial updates before a full refresh clears ghosting (default: `30`).
