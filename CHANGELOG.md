# AirQuality Station – CHANGELOG

## v2.0.0-beta.1 (2026-12-21) – WebFlasher and release packaging
- Added ESP Web Tools flasher (`index.html`, `manifest.json`, committed `webflasher/` images).
- `copy_release.py` post-build script copies bootloader/partitions/boot_app0/app images, updates version metadata, and writes `releases/<version>/` factory + OTA artifacts.
- Firmware version is now `2.0.0-beta.1`.

## v2.0.0-m1 (2026-12-21) – PlatformIO firmware scaffold (Milestone 1)
- New PlatformIO + pioarduino **55.03.313** firmware for ESP32-C6 (Arduino Core 3.3.13 / ESP-IDF 5.5.6).
- Custom 8 MB partition table with dual OTA slots and LittleFS.
- SEN55 I²C driver, GxEPD2 4.2" V2 dashboard on a dedicated FreeRTOS task, 24 h RAM history with periodic LittleFS flush.
- Wi-Fi manager with NVS + AP/captive portal, NTP, mDNS, HA MQTT discovery, REST API, optional webhook, WebUI, HTTP OTA.
- Hardware watchdog enabled; no periodic reboot workaround.
- v1.2.0 ESPHome configuration remains on `main`.

## v1.2.0 (2026-12-20) – Optimization, WebUI Auto-Update & Cleanup
- **HTTP Auto-Update with WebUI-Configurable URL:**
  - Added `http_request` (`buffer_size_rx: 2048`, `timeout: 15s`, `verify_ssl: false` to handle GitHub redirects and local HTTPS servers).
  - Added `ota: platform: http_request` (`id: ota_http`) alongside `platform: esphome`, sharing display update automations (`on_begin`/`on_end`/`on_error`) and pausing the 60s display interval during updates.
  - Added `update: platform: http_request` (`id: firmware_update`, `update_interval: 6h`) with `esphome.project.version` (`1.2.0`) for version checks via `manifest.json`.
  - Added WebUI text entity **`Firmware Update URL`** (`id: ota_update_url`, `restore_value: true`) applying the manifest URL live and on boot via `set_source_url()`.
  - Added WebUI button **`Check for Update`** (`id: button_check_update`) for on-demand checks.
- **Entity Cleanup & Wiring:**
  - Removed 8 unused placeholder `text` entities (`sen55_refresh_interval_text`, `wifi_status_check_interval`, `web_username`, `web_password`, `ota_key_text`, `ha_key_text`, `ap_ssid_text`, `ap_password_text`), unused `screen_update_delay`, and 3 unused globals.
  - Wired **`Temperature offset (°C)`** (`id: temperature_offset`) as a live filter on the SEN55 temperature sensor.
  - Wired **`Full screen refresh every`** (`id: full_screen_refresh_every`, default `30`) to `epaper_display.set_full_update_every()` on change, on boot, and after manual full refreshes.
- **ESPHome 2026.12.1 Deprecation Fixes & Security:**
  - Updated SEN55 `voc`/`nox` to `voc_index`/`nox_index`.
  - Explicitly set `web_server.auth.type: digest`.
  - Moved all credentials to `secrets.yaml` (committed file contains placeholders only).
- **Build Verification:** `esphome config` and `esphome compile` pass with 0 errors on ESPHome 2026.12.1 (ESP-IDF 6.1.1; RAM 37.0%, Flash 67.9%).

---

## v1.1 – Fix: E-Ink friert nach ~24h ein

File: `airquality-station-fixed.yaml` (based on the original YAML, only targeted changes; all pages/lambdas, graphs, SEN55, web_server, api, ota, keys and passwords unchanged)

## Root cause (most likely)
The ePaper was refreshed from **many paths at once**: every SEN55 channel (`on_value` of temp, humidity, VOC, NOx, PM1/2.5/4/10) plus the SNTP minute trigger plus buttons. Every refresh is a blocking SPI transfer + BUSY wait (several seconds on a full refresh). With the beta driver (PR #6209, `4.20in-v2`) this many refreshes eventually leaves the panel in a stuck state/BUSY timeout. After that, the screen stays frozen until a power cycle.

## Changes
1. **Single display update path: `interval: 60s`** (new section "Intervalle")
   - Shows `page_data_1` and refreshes the display **once per minute** via `script.update_epaper_display`.
   - Paused while an OTA is running or while the device-info page is shown (new globals `global_bool_ota_in_progress`, `global_bool_info_page_active`).
2. **SEN55 sensors no longer trigger the display.** All 8 `on_value` blocks that only called `queue_epaper_display_update` were removed. Filters (throttle/delta) unchanged, so graphs, HA and web UI still get the values.
3. **SNTP `on_time` (every minute) removed** (left as comment). It stacked with the sensor-triggered updates.
4. **`update_epaper_display` script now `mode: single`.** Overlapping requests are skipped, never restarted halfway through a refresh. `queue_epaper_display_update` is kept (still `mode: restart`) but no automatic path calls it anymore. It now uses the single-mode script too.
5. **on_boot** refreshes the boot screen through the single-mode script instead of a direct `component.update`.
6. **Buttons**
   - *Display update*: forces **one** full refresh (before it ran two refreshes: `component.update` + script), then restores `full_update_every` to **30** (before it restored 10, which did not match the config value of 20).
   - *Show airquality*: unchanged (shows page_data_1 + one refresh).
   - *Show device infos* / touch sensor: shows the info page for 15s, then goes back to page_data_1. Pressing again while the page is shown is ignored, so updates no longer stack. The 60s interval is paused during those 15s.
7. **OTA**: removed the `on_progress` display refresh (left as comment). It started a blocking full ePaper refresh on every progress callback during upload, which can stall or break the OTA. on_begin, on_end and on_error still show their pages.
8. **Display config**: `full_update_every: 20 → 30` (fewer full refreshes). Model `4.20in-v2`, `external_components` PR #6209, `reset_duration: 2ms`, `update_interval: never` kept.
   `busy_pin inverted: False` is **kept on purpose** because the display worked for ~24h with it. A comment now says: if the log shows `Timeout while displaying image!`, try `inverted: true`.
9. **Logger `DEBUG → WARN`** (the DEBUG line is left as a comment). This cuts CPU and heap load from streaming logs over the web UI and API.
10. **Font URL**: `http://materialdesignicons.com/cdn/5.8.55/...` returned HTTP 500 during validation. It now points to the same font version on jsdelivr (`@mdi/font@5.8.55`), the same CDN the tiny-icon font already uses. Glyph codes are unchanged.
11. Header comment explains the update strategy. Comment typos fixed (`sscript:afe_restart` → `script:safe_restart`, "refresehs").

## Not changed (on purpose)
- **No periodic reboot or safe_restart.** A reboot would wipe the 24h graph history in RAM. `safe_restart` and the Restart button only run when you trigger them.
- `api.reboot_timeout: 0s`, web_server, api encryption key, OTA password, AP password, graphs (8 × 24h), SEN55 settings.
- The `screen_update_delay` number entity is still unused (as before). The interval is fixed at 60s.

## If it still freezes (next diagnostics, still without reboot)
- When the screen is frozen, check whether `http://airquality-station.local` still responds. If it does, the ESP is alive and only the panel is stuck.
- Temporarily set `logger: level: DEBUG` and look for `Timeout while displaying image!`. If you see it → try `busy_pin: inverted: true`.
- Watch "Free Heap" and "Heap Fragmentation" over 24h. A steady drop would point to a leak rather than the display.
- Hardware: a stable 3.3V/5V supply (SEN55 fan + ePaper refresh peaks) and short SPI/BUSY wires.

## Validation
- `esphome config` and `esphome compile` pass with ESPHome 2026.10.1 (ESP-IDF 5.5.6, external component PR #6209). RAM 35.6% static, flash 61.5%. Only a dummy secrets.yaml was used. Not flashed or tested on hardware.
