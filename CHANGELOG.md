# AirQuality Station – CHANGELOG

## v1.2.0 (2026-12-20) – Optimierung, WebUI-Auto-Update & Bereinigung
- **HTTP Auto-Update mit konfigurierbarer WebUI-URL:**
  - `http_request` (mit `buffer_size_rx: 2048`, `timeout: 15s`, `verify_ssl: false` für GitHub-Redirects und lokale HTTPS-Server) hinzugefügt.
  - `ota: platform: http_request` (`id: ota_http`) parallel zu `platform: esphome` ergänzt; beide nutzen dieselben Display-Automationen (`on_begin`/`on_end`/`on_error`) und pausieren das 60s-Display-Intervall während eines Updates.
  - `update: platform: http_request` (`id: firmware_update`, `update_interval: 6h`) mit `esphome.project.version` (`1.2.0`) für saubere Versionsprüfung via `manifest.json` eingerichtet.
  - Neues WebUI-Textfeld **`Firmware Update URL`** (`id: ota_update_url`, `restore_value: true`), das die Manifest-URL per `id(firmware_update).set_source_url(x)` live und nach Neustarts übernimmt.
  - Neuer WebUI-Button **`Check for Update`** (`id: button_check_update`) zum sofortigen Prüfen.
- **Bereinigung & Verdrahtung von WebUI-Entities:**
  - 8 ungenutzte Platzhalter-`text`-Entities (`sen55_refresh_interval_text`, `wifi_status_check_interval`, `web_username`, `web_password`, `ota_key_text`, `ha_key_text`, `ap_ssid_text`, `ap_password_text`), das ungenutzte `number`-Feld `screen_update_delay` sowie 3 ungenutzte Globals entfernt.
  - `temperature_offset` aktiv als Filter auf den SEN55-Temperatursensor geschaltet.
  - `full_screen_refresh_every` (Standard `30`) aktiv mit `epaper_display.set_full_update_every()` verdrahtet (inkl. Boot-Restore und Wiederherstellung nach manuellem Voll-Refresh).
- **ESPHome 2026.12.1 Deprecation-Fixes:**
  - SEN55 `voc`/`nox` auf `voc_index`/`nox_index` aktualisiert.
  - `web_server.auth` explizit auf `type: digest` gestellt.
  - Alle Zugangsdaten vollständig in `secrets.yaml` ausgelagert (GitHub-Version enthält nur Platzhalter).
- **Validierung:** `esphome config` und `esphome compile` mit ESPHome 2026.12.1 (ESP-IDF 6.1.1) fehlerfrei (RAM 37,0 %, Flash 67,9 %).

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
