# AirQuality Station v2 (PlatformIO / ESP32-C6)

Native C++ firmware for the AirQuality Station: **ESP32-C6**, **Sensirion SEN55**, and a **Waveshare 4.2" V2** e-paper panel. Milestone 1 is a compiling PlatformIO scaffold with sensor reads, a dedicated e-paper task, persistent 24 h history, Wi-Fi/captive portal, MQTT Home Assistant discovery, a local REST API, webhook push, WebUI, and HTTP OTA.

The previous **v1.2.0 ESPHome** configuration remains on `main` (`airquality-station.yaml`). This branch is the v2 PlatformIO firmware.

## Hardware (verified)

| Component | Bus / function | ESP32-C6 GPIO |
|---|---|---|
| SEN55 | I²C SDA / SCL | GPIO6 / GPIO7 (address `0x69`) |
| Waveshare 4.2" V2 | SPI CLK / MOSI | GPIO18 / GPIO19 |
| Waveshare 4.2" V2 | CS / DC / RESET / BUSY | GPIO5 / GPIO16 / GPIO4 / GPIO10 |
| Touch button | Active HIGH, 500 ms debounce | GPIO3 |

Board: `esp32-c6-devkitc-1` (8 MB flash).

## Features (Milestone 1)

- PlatformIO + **pioarduino 55.03.313** (Arduino Core **3.3.13**, ESP-IDF **5.5.6**)
- Custom partition table with dual OTA slots and LittleFS
- SEN55: PM1.0, PM2.5, PM4.0, PM10, humidity, temperature, VOC index, NOx index
- Hardware temperature compensation `-2.0 °C` (same as v1) plus a WebUI/NVS software offset
- GxEPD2 dashboard with current readings and 24 h trend graphs
- Partial refresh every 60 s; full refresh every 30 updates by default
- GPIO3 touch shows a 15 s device-info page; display updates pause during OTA
- Dedicated FreeRTOS task for e-paper SPI/BUSY waits
- Hardware watchdog enabled; no periodic reboot
- 24 h history in RAM, flushed to LittleFS every 20 minutes
- Wi-Fi credentials in NVS; AP + captive portal when unconfigured or STA fails
- NTP (`Europe/Berlin`) and mDNS (`airquality-station.local`)
- Home Assistant MQTT Auto-Discovery
- REST API: `GET /api/status`, `GET /api/history`, `POST /api/refresh`, `POST /api/settings`
- Optional HTTP webhook for Homey Pro
- Embedded WebUI for live readings, settings, manual refresh, and firmware upload

## WebFlasher (no PlatformIO required)

Firmware **v2.0.0-beta.1** can be installed from Chrome or Edge with a USB-C **data** cable. The committed `webflasher/` images and `manifest.json` are enough; you do not need to compile first.

### Local WebFlasher (works while the repository is private)

```bash
git clone https://github.com/rockybeachradio/AirQuality-Station.git
cd AirQuality-Station
git checkout cursor/v2-platformio-27a6
python3 -m http.server 8000
```

Open [http://localhost:8000](http://localhost:8000), click **Install**, and select the ESP32-C6 serial port. Localhost is required because WebUSB does not run from a `file://` page.

### GitHub Pages

When Pages is enabled for this repository, open the published site and use the same **Install** button. Relative paths (`manifest.json`, `webflasher/*.bin`) work on both Pages and the local server.

After flashing, the first boot with empty NVS starts the open AP **`AirQuality-Station`**. Join it, complete the captive portal, and save Wi-Fi. Once the station is on your LAN it is at `http://airquality-station.local/`.

## Build and flash with PlatformIO

1. Install [PlatformIO Core](https://platformio.org/install/cli).
2. Clone this branch and build:

```bash
git clone https://github.com/rockybeachradio/AirQuality-Station.git
cd AirQuality-Station
git checkout cursor/v2-platformio-27a6  # v2 firmware branch; `main` keeps ESPHome v1.2.0
pio run
```

`pio run` also refreshes `webflasher/` (`bootloader.bin`, `partitions.bin`, `boot_app0.bin`, `AirQualityStation.bin`), updates `manifest.json` / `version.json`, and writes gitignored artifacts under `releases/<version>/` (`firmware.factory.bin`, `firmware.ota.bin` + MD5).

3. Flash firmware and (optional) an empty LittleFS image:

```bash
pio run -t upload
pio run -t uploadfs
```

No real credentials are stored in this repository. Wi-Fi, MQTT, and webhook secrets are entered in the WebUI and kept in NVS.

## REST API

| Method | Path | Purpose |
|---|---|---|
| GET | `/api/status` | Live readings, Wi-Fi/MQTT state, firmware |
| GET | `/api/history` | 24 h ring buffer as JSON |
| POST | `/api/refresh` | Force a full e-paper refresh |
| POST | `/api/settings` | Update Wi-Fi, MQTT, webhook, offset, refresh interval |
| POST | `/update` | HTTP OTA (`firmware.bin` multipart upload) |

`POST /api/settings` accepts JSON. Omit password fields to leave stored secrets unchanged.

## Home Assistant MQTT

Enable MQTT in the WebUI. Discovery topics use prefix `homeassistant` and node `airquality-station`. State is published as JSON on `airquality-station/state`. Commands:

- `airquality-station/cmd/refresh`
- `airquality-station/cmd/temp_offset`
- `airquality-station/cmd/full_refresh`

## Homey Pro Integration

The companion Homey Pro app lives at [rockybeachradio/Homey-AirQuality-Station](https://github.com/rockybeachradio/Homey-AirQuality-Station).

It connects **locally** to the station over mDNS (`airquality-station.local`) and the REST JSON API:

- `GET /api/status` — live SEN55 readings and device state
- `GET /api/history` — 24 h ring buffer

The Homey app stores native **Insights** history and can show a dashboard widget. No cloud relay is required; Homey Pro and the station only need to share the same LAN.

The firmware can also push the same snapshot to an optional webhook URL every 60 s if you prefer a Homey flow over the companion app.

## Stability notes

- Display SPI and BUSY waits run only on the e-paper task, so sensor reads, Wi-Fi, MQTT, and HTTP stay responsive.
- History is accumulated in RAM and written to LittleFS every 20 minutes to limit flash wear.
- The task watchdog resets a hung firmware image. There is no timed reboot workaround.
- v1 ESPHome files (`airquality-station.yaml`, `secrets.yaml`) stay in the tree as the previous-generation reference.

## Pinning

`platformio.ini` pins:

- platform: `pioarduino/platform-espressif32` release **55.03.313**
- GxEPD2 1.6.9, Adafruit GFX 1.12.4
- Sensirion I2C SEN5X 0.3.0 + Sensirion Core 0.7.3
- ArduinoJson 7.4.2, PubSubClient 2.8
