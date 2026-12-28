# AirQuality Station v2 (ESP32-C6)

Native C++ firmware (**PlatformIO + `pioarduino`**) for the **AirQuality Station** built on an **ESP32-C6**, **Sensirion SEN55**, a **Waveshare 4.2" V2** E-Paper display, and a separate **5 V USB-C PD** power board.

> **Flash directly in your browser (Chrome / Edge):**
> **[Open the AirQuality Station WebFlasher](https://rockybeachradio.github.io/AirQuality-Station/)** — no PlatformIO, no local checkout, and no compilation required.

> **Legacy ESPHome v1:** The previous ESPHome firmware (`v1.2.0`) remains archived under tag [`v1.2.0`](https://github.com/rockybeachradio/AirQuality-Station/releases/tag/v1.2.0).

---

## Hardware

### Bill of Materials

| Component | Role |
|---|---|
| ESP32-C6 DevKitC-1 | Controller (`esp32-c6-devkitc-1`, 8 MB flash) |
| 5 V USB-C PD power board | Separate supply, configured / fixed at **5 V** output |
| Sensirion SEN55 | PM1.0–PM10, humidity, temperature, VOC, and NOx (I²C address `0x69`) |
| Waveshare 4.2" V2 E-Paper | 400×300 SPI display |
| HW-763 (TTP223) | Capacitive touch button |

- **Board:** `esp32-c6-devkitc-1` (8 MB flash)
- **Resource usage (`v2.5.0`):** RAM **37.5%** (123,024 / 327,680 B), Flash **49.3%** (1,551,399 / 3,145,728 B). The OTA app slot is 3,145,728 B, so the image still fits with comfortable headroom.

### Wiring Diagram

![Wiring Diagram](docs/images/wiring-diagram.png)

The station is powered from a **separate 5 V USB-C PD board**. That board’s `5V` rail feeds the ESP32-C6 `5V` pin and the SEN55 `VDD` pin. The ESP32-C6 onboard regulator then supplies a regulated `3V3` rail for the E-Paper and the touch button. All modules share a common `GND`.

### Power Distribution

| From | To | Notes |
|---|---|---|
| USB-C PD `5V` | ESP32-C6 `5V` | Feeds the onboard 3.3 V regulator so `3V3` stays at 3.3 V |
| USB-C PD `5V` | SEN55 `VDD` | SEN55 needs **4.5–5.5 V** for the fan and laser |
| USB-C PD `GND` | ESP32-C6, SEN55, E-Paper, TTP223 `GND` | Common ground |
| ESP32-C6 `3V3` | Waveshare 4.2" V2 `VCC` | Display logic and panel supply |
| ESP32-C6 `3V3` | HW-763 (TTP223) `VCC` | **3.3 V only** |

> **Safety:** Do **not** power the TTP223 from 5 V. Its `I/O` pin outputs `VCC` level, and ESP32-C6 GPIOs are strictly **3.3 V** (not 5 V tolerant).

### Pinout

Pin assignments match `include/config.h`.

**Sensirion SEN55** (I²C, address `0x69`):

| SEN55 pin | Connection |
|---|---|
| `VDD` | USB-C PD `5V` |
| `GND` | Common `GND` |
| `SDA` | ESP32-C6 `GPIO6` (3.3 V logic) |
| `SCL` | ESP32-C6 `GPIO7` (3.3 V logic) |
| `SEL` | `GND` (selects I²C mode) |

**Waveshare 4.2" V2 E-Paper** (SPI):

| E-Paper pin | Connection |
|---|---|
| `VCC` | ESP32-C6 `3V3` |
| `GND` | Common `GND` |
| `CLK` | `GPIO18` |
| `DIN` (`MOSI`) | `GPIO19` |
| `CS` | `GPIO5` |
| `DC` | `GPIO16` (labeled **`TX`** on ESP32-C6 DevKitC-1) |
| `RST` | `GPIO4` |
| `BUSY` | `GPIO10` (not inverted) |

**HW-763 (TTP223) capacitive touch button** (jumpers `A` and `B` open = Active-HIGH, Momentary):

| TTP223 pin | Connection |
|---|---|
| `VCC` | ESP32-C6 `3V3` (**3.3 V only**) |
| `GND` | Common `GND` |
| `I/O` | ESP32-C6 `GPIO3` (labeled **`3`** on ESP32-C6 DevKitC-1) |

A short press of the GPIO3 touch button opens the info/QR page; holding it for 10 s resets Wi-Fi. Keep SPI and `BUSY` leads short.

---

## Features

- **Platform:** PlatformIO + `pioarduino` **55.03.313** (Arduino Core **3.3.13**, ESP-IDF **5.5.6**), custom dual-OTA + LittleFS partition table
- **All 8 SEN55 measurements:** PM1.0, PM2.5, PM4.0, PM10, humidity, temperature, VOC index, and NOx index
- **Temperature calibration:** `-2.0 °C` hardware compensation plus an additional WebUI/NVS software offset
- **E-Paper dashboard (`GxEPD2`):** Current readings and 24-hour trend sparklines for all 8 channels, with units after each value (`°C`, `%`, `Idx` for VOC/NOx, `µg/m³` for PM1.0–PM10); header shows the custom device name (truncated), `HH:MM`, a Wi-Fi icon, and a warning triangle when any reading is outside its configured threshold; out-of-range values are inverted; partial refresh every 60 s and configurable full refresh (default: every 30 updates)
- **Dedicated FreeRTOS display task:** SPI and BUSY waits never block sensor reads, Wi-Fi, MQTT, or the web server; display updates pause automatically during OTA
- **Touch button (GPIO3):** Short press opens a 15-second device-info page with a WebUI QR code. Holding GPIO3 for 10 seconds clears Wi-Fi credentials and starts the `AirQuality-Station` captive portal.
- **Persistent 24h history:** Ring buffer in RAM flushed to LittleFS every 20 minutes so graphs survive reboots and OTA updates without wearing out flash
- **Long-term stability:** Hardware task watchdog enabled, no periodic reboot workaround
- **Zero hardcoded secrets:** Wi-Fi, MQTT, webhook, thresholds, static IP, and optional WebUI credentials are stored in NVS via the built-in WebUI or AP captive portal
- **Dedicated Captive Portal Wi-Fi setup (`v2.1.2`):** In AP mode the iPhone/Android captive page is a compact Wi-Fi-only form. Nearby SSIDs are pre-scanned before the hotspot starts and served from cache, with a non-blocking Rescan so the `AirQuality-Station` AP stays connected. After joining LAN Wi-Fi, `GET /` serves the full three-tab WebUI.
- **Captive-portal Wi-Fi scan and live connection test:** SSID dropdown, AP+STA credential check with success/failure banners, and `/api/wifi/status` so a wrong password no longer drops the setup AP without feedback
- **Graphical WebUI (`v2.5.0`):** Three tabs (`AirQuality`, `Thresholds`, `Settings`) with a custom device name, English/German language, °C/°F display conversion, overall air-quality status, dew point and absolute humidity, `1 h` / `6 h` / `24 h` chart zoom, Min/Max/Avg legends, larger 2-column charts, hover tooltips that include Info/Warn thresholds, OK/Info/Warn badges, Info (amber) and Warn (red) threshold lines, DHCP/static IPv4, IPv6 auto/static, optional HTTP Basic Auth, factory reset, CSV 24h history export on Settings, System Info, and GitHub OTA with automatic update checks plus detailed red error reasons. The header shows an SVG Wi-Fi icon, a digital Touch button, and hides MQTT/Webhook badges unless they are in error. Background polling pauses on Thresholds and Settings so editing never jumps. Internal temperatures stay in °C for Homey Pro and MQTT.
- **Two-level thresholds:** Info and Warn limits are stored in NVS. The Thresholds tab shows each metric as a card with an Optimal pill and an aligned Info/Warn Min/Max matrix. Warn thresholds keep driving e-paper, MQTT, and Homey `alerts` booleans; Info thresholds are WebUI guidance. `/api/status` still exposes the original Warn field names for Homey Pro.
- **Smart-home integrations:** Home Assistant **MQTT Auto-Discovery**, local **REST JSON API**, optional **HTTP webhook**, mDNS (`airquality-station.local`), and companion **Homey Pro App**
- **HTTP OTA:** Upload new `firmware.ota.bin` images directly from the WebUI, or check/install the latest GitHub Release (`firmware.ota.bin`) with live progress

---

## E-Paper Display

![Waveshare 4.2 inch V2 E-Paper dashboard showing live SEN55 readings and 24-hour sparklines](docs/images/epaper-dashboard.png)

The station drives a **Waveshare 4.2" V2** black-and-white panel at **400×300** pixels. The dashboard header shows the custom device name on the top-left (truncated so it never overlaps the clock or Wi-Fi icon), a bold `HH:MM` clock aligned with the graphs, and a Wi-Fi signal icon on the top-right. When any reading is outside its configured Warn threshold, a warning triangle appears beside the Wi-Fi icon.

All eight SEN55 channels are listed as live rows:

| Row | Unit |
|---|---|
| `Temp` | `°C` |
| `RH` | `%` |
| `VOC`, `NOx` | `Idx` |
| `PM1.0`, `PM2.5`, `PM4.0`, `PM10` | `µg/m³` |

Each row ends with a framed 24-hour sparkline. An out-of-range value is drawn as an inverted black alert pill, matching the warning triangle in the header.

The display partial-refreshes every **60 seconds** and performs a full refresh on a configurable interval (default: every 30 updates). A **short press** of the GPIO3 touch button opens a 15-second Device Info page with a WebUI QR code. A **10-second long press** clears Wi-Fi credentials and starts the `AirQuality-Station` captive portal.

---

## Web Interface (WebUI)

After the station joins the LAN, open **`http://airquality-station.local/`** (or the mDNS name derived from the custom device name, or the IP shown on the Device Info page). The WebUI has three tabs: **AirQuality**, **Thresholds**, and **Settings**. The header Wi-Fi icon is green when connected and red with a slash when disconnected; hover shows SSID and RSSI. MQTT and Webhook badges appear only when those services are enabled and failing.

### AirQuality

![WebUI AirQuality tab with live sensor cards, OK/Info/Warn badges, and 24-hour trend charts](docs/images/webui-airquality.png)

The AirQuality tab opens with an overall air-quality banner (**OK** / **Info** / **Warn**) whose background follows the live status: card blue when OK, amber tint when Info, red tint when Warn. The banner includes a taller OK/Info/Warn timeline computed in the browser from `/api/history` and the active thresholds, plus a `1 h` | `6 h` | `24 h` chart zoom selector. A **Derived Climate** strip shows dew point and absolute humidity with the same white 18 px headings and `(i)` buttons as the metric cards. Each SEN55 card then shows a white **Temperature** / **VOC** / **NOx** / PM heading, the current value and unit, a top-right status badge (**OK** green, **Info** amber, **Warn** red), a trend chart for the selected window, and `Min · Max · Avg` (`Ø` in German). Hover or touch tooltips show the sample value plus the live Info and Warn thresholds (temperature converted to °F when selected). Amber dashed lines mark Info thresholds and red dashed lines mark Warn thresholds. VOC and NOx cards also show the Sensirion `1–500` index scale. The Info / Warn line legend sits at the bottom of this tab.

### Thresholds

![WebUI Thresholds tab with Optimal pills, Info and Warn limits, and the hysteresis explanation panel](docs/images/webui-thresholds.png)

The Thresholds tab presents each metric as a card with an **Optimal** recommendation pill and aligned **Info** / **Warn** rows. Temperature and humidity use editable `Min`/`Max` limits. VOC, NOx, and PM1.0–PM10 use a `Max` limit; VOC and NOx cards show a `1–500` scale badge. Warn limits drive the e-paper alerts, MQTT, and Homey `alerts` flags. Info limits are WebUI guidance.

Hysteresis is configurable in its own card in the thresholds grid. The circular **`(i)`** button opens the same floating popover used on AirQuality cards and explains how hysteresis keeps alerts from flickering when a reading sits on a threshold. Temperature and Humidity keep **Min** / **Max** headers; VOC, NOx, and PM rows omit the unused `Max` label. Each input shows its unit inline. VOC and NOx cards keep the `1–500` scale badge; other cards omit the duplicate top-right unit. **Save Thresholds** writes the values to NVS. **Reset to Recommended Defaults** loads the firmware defaults so they can be reviewed before saving.

### Settings

![WebUI Settings tab with Wi-Fi, network, authentication, MQTT, webhook, display, SEN55 cleaning, backup, and OTA cards](docs/images/webui-settings.png)

The Settings tab groups the station configuration into cards:

- **Wi-Fi:** nearby-network scanner, manual SSID entry, and captive-portal setup
- **Network:** DHCP or static IPv4, IPv6 `off` / `auto` (SLAAC) / `static` ULA, optional **WebUI URL** for reverse-proxy access, plus the current IPv4/IPv6 addresses, MAC, RSSI, and mDNS name
- **Device name:** custom friendly name used by the WebUI, e-paper header, MQTT discovery, Basic Auth realm, and mDNS hostname
- **Authentication:** optional HTTP Basic Auth for the WebUI and protected APIs, with Active/Off status
- **MQTT:** Home Assistant MQTT auto-discovery broker settings (hostname or IPv6 literal)
- **Webhook:** optional HTTP JSON push, including Homey Pro flows and IPv6 URLs such as `http://[fd00::1]:8080/path`
- **Display:** temperature software offset, full-refresh interval, and the read-only 60 s E-Paper update interval
- **SEN55 Auto-Clean:** automatic fan cleaning every 7 days, plus **Clean SEN55 Fan Now**
- **System Info:** live CPU load, heap, app-partition, and LittleFS usage with peaks since boot
- **Configuration Backup:** JSON export/import of NVS settings (secrets omitted)
- **History Export:** **CSV 24h** download of the history ring buffer
- **Firmware Update:** opening Settings automatically checks GitHub Releases; **Last checked** shows the localized time of the latest GitHub check; one-click OTA (`firmware.ota.bin`) shows live progress or a detailed red error, and a manual upload remains available
- **Factory Reset:** confirmation dialog, then `POST /api/factory-reset` erases NVS settings and Wi-Fi credentials and reboots into AP setup mode

The top-right header **Touch** button is blue at rest. A short hardware press on GPIO3, or a mouse click on the button, turns it green for 1 s and opens the E-Paper device-info page. Holding the hardware button keeps the header button green for the whole hold. A mouse click never starts the 10 s Wi-Fi reset.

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

## Networking

The station is dual-stack on the LAN Wi-Fi STA interface. The captive-portal AP stays IPv4-only.

### IPv6

- Default **IPv6 mode** is `auto` (SLAAC). After STA connect the firmware calls `WiFi.enableIPv6()` so the ESP32-C6 can take a link-local address and any prefix advertised by the router, including a ULA such as `fd00:dead:beef:20::/64`.
- **Static** mode stores an address (for example `fd00:dead:beef:20::50`), prefix length (default 64), optional IPv6 gateway, and optional IPv6 DNS. The address is applied on the STA interface with `esp_netif_add_ip6_address()` after connect/reconnect.
- **Off** disables IPv6 on STA.
- IPv4 DHCP/static settings are unchanged.
- `GET /api/status` lists every current IPv6 address in the `ipv6` array (`link_local`, `ula`, `global`, and whether the address is the configured static address). The Settings network card and the E-Paper device-info page show the same addresses.
- The Arduino `WebServer` in Core 3.3.13 binds a dual-stack IPv6 socket (`::` with IPv4-mapped IPv4), so both `http://10.0.20.50/` and `http://[fd00:dead:beef:20::50]/` reach the WebUI when those addresses exist.
- mDNS announces the hostname and also enables/announces IPv6 (AAAA) on the STA interface.

### IPv4 preference for internet targets

Arduino Core 3.3.13 prefers AAAA lookups when the STA interface has a global or unique-local IPv6 address. On a ULA-only LAN with no public IPv6 that preference makes GitHub, NTP, and other internet hostnames hang. Firmware therefore resolves internet names to an **A / IPv4** address first and uses IPv6 only when the target is an IPv6 literal or has no A record. This applies to GitHub OTA check/download, NTP, MQTT broker hostnames, and webhook hostnames.

### Reverse proxy (Nginx Proxy Manager)

Point the proxy at the station **IPv4** address, for example `10.0.20.50:80`. Do not use an IPv6 ULA as the upstream unless the proxy host itself has working IPv6 routing to that VLAN.

Manual `firmware.ota.bin` uploads are larger than the default Nginx body limit. In the proxy host **Advanced** config add:

```nginx
client_max_body_size 8m;
```

Set **WebUI URL** in Settings to the public HTTPS name, for example `https://airqualitystation.mnet.menrath.net`. The E-Paper device-info QR code and URL text then use that address. Leave the field empty to fall back to `http://<station-ip>/`.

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
| `GET` | `/api/status` | Live SEN55 readings, dew point, absolute humidity, Wi-Fi/MQTT state, firmware version, Warn `alerts`, Info `info_alerts`, `overall_status`, thresholds (Homey-compatible), plus `web_url`, `display_interval_s`, `ipv6_mode`, `ipv6`, `system`, and `ota.last_check` |
| `GET` | `/api/history` | 24 h ring buffer as JSON |
| `POST` | `/api/refresh` | Trigger an immediate full E-Paper refresh |
| `GET`/`POST` | `/api/settings` | Read or update device name, Wi-Fi, MQTT, webhook, Warn and Info thresholds, IPv4/IPv6 network, `web_url`, WebUI auth, temperature offset, and refresh interval (omit password fields to keep existing secrets) |
| `GET` | `/api/touch` | Live GPIO3 touch diagnostic: `{"pressed":bool,"raw":0/1,"armed":bool,"press_count":n,"last_press_ms":n}` |
| `POST` | `/api/touch/press` | Same action as a short hardware touch (device-info page). Never starts the 10 s Wi-Fi reset. Requires Basic Auth when a password is set |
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
| `POST` | `/api/factory-reset` | Erase NVS settings and Wi-Fi credentials, then reboot into AP setup mode |
| `POST` | `/update` | HTTP OTA firmware upload (`firmware.ota.bin` multipart) |

When a WebUI password is set, `/`, `/api/settings`, `/api/touch`, `/api/touch/press`, `/update`, `/api/wifi/*`, `/api/ota/check`, `/api/ota/install`, `/api/config/export`, `/api/config/import`, and `/api/factory-reset` require HTTP Basic Auth. `GET /api/status`, `GET /api/history`, `GET /api/history.csv`, `POST /api/refresh`, and `POST /api/sen55/clean` stay open on the LAN for Homey Pro. `/api/status` includes `device_name`, `alerts`, `info_alerts`, `overall_status`, `dew_point`, `abs_humidity`, `thresholds` (including `hysteresis_pct`), `ota`, `system`, and `ipv6` while keeping all v2.0.0 fields.

`system` reports `cpu_pct` / `cpu_peak_pct`, `heap_pct` / `heap_peak_pct` plus used/total/free/min-free KB, app partition `app_pct` and used/max MB, and LittleFS `fs_pct` plus used/total KB. CPU load uses FreeRTOS run-time stats on the ESP32-C6 idle task, with a 1 s idle-hook fallback, and is clamped to 0–100 %.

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
