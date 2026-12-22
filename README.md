# AirQuality Station v2 (ESP32-C6)

Native C++ firmware (**PlatformIO + `pioarduino`**) for the **AirQuality Station** built on an **ESP32-C6**, **Sensirion SEN55**, and a **Waveshare 4.2" V2** E-Paper display.

> **Flash directly in your browser (Chrome / Edge):**
> **[Open the AirQuality Station WebFlasher](https://rockybeachradio.github.io/AirQuality-Station/)** — no PlatformIO, no local checkout, and no compilation required.

> **Legacy ESPHome v1:** The previous ESPHome firmware (`v1.2.0`) remains archived under tag [`v1.2.0`](https://github.com/rockybeachradio/AirQuality-Station/releases/tag/v1.2.0).

---

## Hardware

| Component | Bus / Function | ESP32-C6 GPIO |
|---|---|---|
| Sensirion SEN55 | I²C SDA / SCL | GPIO6 / GPIO7 (address `0x69`) |
| Waveshare 4.2" V2 E-Paper | SPI CLK / MOSI | GPIO18 / GPIO19 |
| Waveshare 4.2" V2 E-Paper | CS / DC / RESET / BUSY | GPIO5 / GPIO16 / GPIO4 / GPIO10 |
| Touch button | Active HIGH; short press opens the info/QR page, hold 10 s to reset Wi-Fi | GPIO3 |

- **Board:** `esp32-c6-devkitc-1` (8 MB flash)
- **Resource usage (`v2.2.1`):** RAM **31.9%** (104,504 / 327,680 B), Flash **46.9%** (1,476,063 / 3,145,728 B)

---

## Features

- **Platform:** PlatformIO + `pioarduino` **55.03.313** (Arduino Core **3.3.13**, ESP-IDF **5.5.6**), custom dual-OTA + LittleFS partition table
- **All 8 SEN55 measurements:** PM1.0, PM2.5, PM4.0, PM10, humidity, temperature, VOC index, and NOx index
- **Temperature calibration:** `-2.0 °C` hardware compensation plus an additional WebUI/NVS software offset
- **E-Paper dashboard (`GxEPD2`):** Current readings and 24-hour trend sparklines for all 8 channels, with units after each value (`°C`, `%`, `Idx` for VOC/NOx, `µg/m³` for PM1.0–PM10); header shows `HH:MM`, a Wi-Fi icon, and a warning triangle when any reading is outside its configured threshold; out-of-range values are inverted; partial refresh every 60 s and configurable full refresh (default: every 30 updates)
- **Dedicated FreeRTOS display task:** SPI and BUSY waits never block sensor reads, Wi-Fi, MQTT, or the web server; display updates pause automatically during OTA
- **Touch button (GPIO3):** Short press opens a 15-second device-info page with a WebUI QR code. Holding GPIO3 for 10 seconds clears Wi-Fi credentials and starts the `AirQuality-Station` captive portal.
- **Persistent 24h history:** Ring buffer in RAM flushed to LittleFS every 20 minutes so graphs survive reboots and OTA updates without wearing out flash
- **Long-term stability:** Hardware task watchdog enabled, no periodic reboot workaround
- **Zero hardcoded secrets:** Wi-Fi, MQTT, webhook, thresholds, static IP, and optional WebUI credentials are stored in NVS via the built-in WebUI or AP captive portal
- **Dedicated Captive Portal Wi-Fi setup (`v2.1.2`):** In AP mode the iPhone/Android captive page is a compact Wi-Fi-only form. Nearby SSIDs are pre-scanned before the hotspot starts and served from cache, with a non-blocking Rescan so the `AirQuality-Station` AP stays connected. After joining LAN Wi-Fi, `GET /` serves the full three-tab WebUI.
- **Captive-portal Wi-Fi scan and live connection test:** SSID dropdown, AP+STA credential check with success/failure banners, and `/api/wifi/status` so a wrong password no longer drops the setup AP without feedback
- **Graphical WebUI (`v2.2.1`):** Three tabs (`AirQuality`, `Thresholds`, `Settings`) with complete units, 24 h SVG trends, OK/Info/Warn badges, Info (amber) and Warn (red) threshold lines, DHCP/static IP, optional HTTP Basic Auth, and OTA upload with the installed firmware version shown above the file picker. Background polling pauses on Thresholds and Settings so editing never jumps.
- **Two-level thresholds:** Info and Warn limits are stored in NVS. The Thresholds tab shows each metric as a card with an Optimal pill and an aligned Info/Warn Min/Max matrix. Warn thresholds keep driving e-paper, MQTT, and Homey `alerts` booleans; Info thresholds are WebUI guidance. `/api/status` still exposes the original Warn field names for Homey Pro.
- **Smart-home integrations:** Home Assistant **MQTT Auto-Discovery**, local **REST JSON API**, optional **HTTP webhook**, mDNS (`airquality-station.local`), and companion **Homey Pro App**
- **HTTP OTA:** Upload new `firmware.ota.bin` images directly from the WebUI, or check/install the latest GitHub Release (`firmware.ota.bin`) with live progress

---

## Flashing

### Option 1: Browser WebFlasher (Recommended)

1. Connect the ESP32-C6 to your computer with a **USB-C data cable**.
2. Open the **[AirQuality Station WebFlasher](https://rockybeachradio.github.io/AirQuality-Station/)** in **Chrome** or **Edge**.
3. Click **Install**, select the ESP32-C6 serial port, and follow the prompts.

### Option 2: `esptool` with Pre-Built Release Binaries

Download `firmware.factory.bin` from the [latest GitHub Release](https://github.com/rockybeachradio/AirQuality-Station/releases/latest) and flash it at offset `0x0`:

```bash
esptool.py --chip esp32c6 write_flash 0x0 firmware.factory.bin
```

### First Boot & Wi-Fi Setup

On first boot with empty NVS, the station starts an open Wi-Fi access point named **`AirQuality-Station`**. Connect to it; the captive portal opens a lightweight **Wi-Fi Setup** page (`v2.1.2`). Pick or type your SSID and save. The station keeps the AP up while it tests the LAN connection and reports success (with the new IP) or a failure reason. Once connected, open **`http://airquality-station.local/`** (or the IP shown on the E-Paper info page / GPIO3 QR code). If Wi-Fi needs to be changed later, hold the GPIO3 touch button for 10 seconds to reset credentials and reopen the captive portal.

---

## Smart Home Integrations

### Homey Pro (Companion App)

Use the dedicated Homey Pro SDK v3 app: **[HomeyPro-AirQuality-Station-App](https://github.com/rockybeachradio/HomeyPro-AirQuality-Station-App)**.

- Connects **locally** over mDNS (`airquality-station.local`) or manual IP via `GET /api/status` and `GET /api/history` — no cloud or MQTT broker required.
- Exposes all 8 SEN55 sensors and Wi-Fi RSSI in a single native device tile with long-term **Homey Insights** history, EN/DE Flow cards, and a **Homey Dashboard Widget** with a 24 h trend sparkline.
- Alternatively, configure the firmware's optional **HTTP Webhook** in the WebUI to push JSON snapshots every 60 s directly to a Homey Flow.

### Home Assistant (MQTT Auto-Discovery)

Enable MQTT in the WebUI and enter your broker credentials. The station publishes Home Assistant MQTT Auto-Discovery configs under prefix `homeassistant` (node `airquality-station`) and state JSON on `airquality-station/state`.

Command topics:
- `airquality-station/cmd/refresh`
- `airquality-station/cmd/temp_offset`
- `airquality-station/cmd/full_refresh`

---

## Local REST API

| Method | Path | Description |
|---|---|---|
| `GET` | `/api/status` | Live SEN55 readings, Wi-Fi/MQTT state, firmware version, thresholds (Homey-compatible) |
| `GET` | `/api/history` | 24 h ring buffer as JSON |
| `POST` | `/api/refresh` | Trigger an immediate full E-Paper refresh |
| `GET`/`POST` | `/api/settings` | Read or update Wi-Fi, MQTT, webhook, Warn and Info thresholds, network, WebUI auth, temperature offset, and refresh interval (omit password fields to keep existing secrets) |
| `GET` | `/api/wifi/scan` | Cached nearby SSIDs as `[{"ssid":"...","rssi":-55,"secure":true}]` (no blocking radio scan) |
| `GET` | `/api/wifi/scan?rescan=1` | Start a non-blocking async rescan; returns `{"scanning":true,"networks":[...]}` |
| `GET` | `/api/wifi/scan?status=1` | Async scan status: `{"scanning":bool,"networks":[...]}` |
| `GET` | `/api/wifi/status` | Live STA test state (`idle` / `connecting` / `connected` / `failed`), IP, and reason |
| `POST` | `/api/ota/check` | Check GitHub Releases for a newer `firmware.ota.bin` |
| `POST` | `/api/ota/install` | Download and flash the latest GitHub `firmware.ota.bin`, then reboot |
| `POST` | `/api/sen55/clean` | Start SEN55 fan cleaning (`startFanCleaning`) |
| `GET` | `/api/history.csv` | 24 h history as CSV (`timestamp,temp,humidity,voc,nox,pm1,pm25,pm4,pm10`) |
| `GET` | `/api/config/export` | Download NVS settings as `airquality-config.json` (secrets omitted) |
| `POST` | `/api/config/import` | Apply a JSON config backup to NVS |
| `POST` | `/update` | HTTP OTA firmware upload (`firmware.ota.bin` multipart) |

When a WebUI password is set, `/`, `/api/settings`, `/update`, `/api/wifi/*`, `/api/ota/check`, `/api/ota/install`, `/api/config/export`, and `/api/config/import` require HTTP Basic Auth. `GET /api/status`, `GET /api/history`, `GET /api/history.csv`, `POST /api/refresh`, and `POST /api/sen55/clean` stay open on the LAN for Homey Pro. `/api/status` includes `alerts`, `thresholds` (including `hysteresis_pct`), and `ota` objects while keeping all v2.0.0 fields.

---

## Building from Source (PlatformIO)

1. Install [PlatformIO Core](https://platformio.org/install/cli).
2. Clone `main` and build:

```bash
git clone https://github.com/rockybeachradio/AirQuality-Station.git
cd AirQuality-Station
pio run
```

`pio run` automatically updates `webflasher/` (`bootloader.bin`, `partitions.bin`, `boot_app0.bin`, `AirQualityStation.bin`), `manifest.json`, and `version.json`, and outputs gitignored release artifacts under `releases/<version>/` (`firmware.factory.bin`, `firmware.ota.bin`, MD5).

3. Upload via USB:

```bash
pio run -t upload
```

### Pinned Dependencies (`platformio.ini`)

- Platform: `pioarduino/platform-espressif32` **55.03.313**
- `GxEPD2` 1.6.9, `Adafruit GFX` 1.12.4
- `Sensirion I2C SEN5X` 0.3.0, `Sensirion Core` 0.7.3
- `ArduinoJson` 7.4.2, `PubSubClient` 2.8
