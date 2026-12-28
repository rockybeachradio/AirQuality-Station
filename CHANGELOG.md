# AirQuality Station – CHANGELOG

## [2.5.0] (2026-12-28)
- **AirQuality timeline:** The overall OK/Info/Warn step chart is 180 px tall with larger lane labels so the plot is no longer a flat strip across the card.
- **Derived Climate headings:** Dew Point and Absolute Humidity now use the same white 18 px / 700-weight titles and 22×22 px `(i)` buttons as the other metric cards.
- **Chart tooltips:** Metric hover/touch tooltips include the live Info and Warn thresholds with units. Temperature thresholds convert to °F when that unit is selected.
- **Live status colour:** The overall Air Quality card background is card blue when OK, amber when Info, and red when Warn, and updates on every status poll.
- **Legend move:** The `-- Info -- Warn` line legend moved from the top of Thresholds to the bottom of the AirQuality tab.
- **Thresholds cards:** Duplicate top-right units are removed when the same unit already sits beside the inputs. VOC/NOx keep the `1–500` scale badge. The Thresholds legend is gone.
- **System Info:** Settings shows CPU load (current + peak since boot), heap usage (current + peak via `ESP.getMinFreeHeap()`, plus used/total KB), app-partition usage (sketch vs OTA slot), and LittleFS usage. Values are published under `GET /api/status` `system` and refresh every 3 s while Settings is open. CPU load uses FreeRTOS run-time stats (`CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS` is enabled in the prebuilt ESP32-C6 sdkconfig) with a 1 s idle-hook fallback, and is clamped to 0–100 %.
- **Display interval:** Display & Calibration shows the 60 s E-Paper update interval as a read-only value.
- **Wi-Fi scan spacing:** Settings and the AP setup portal add extra space between each SSID and its signal-strength indicator.
- **OTA last checked:** The Firmware Update card shows the localized date/time of the last GitHub check under Current Version.
- **OTA `Release tag missing.`:** The GitHub check parsed `HTTPClient::getStream()`, which returns the raw TLS socket and does **not** decode the HTTP body. A truncated, empty, or non-release JSON object therefore deserialized without `tag_name` and the firmware reported `Release tag missing.` even when the real failure was an HTTP error, rate limit, or incomplete body. Opening Settings also auto-started a check that could overlap a manual click. The checker now rejects overlapping checks, sends User-Agent / Accept / API-version headers, inspects the HTTP status first (including 403/429 rate-limit reset time), reads the body with `writeToStream()` so Content-Length and chunked encoding are decoded, parses with an ArduinoJson filter for `tag_name` / `assets` / `message`, retries once after 400 ms, and surfaces the precise error instead of `Release tag missing.`
- **WebUI URL:** New optional `web_url` setting (NVS key `web_url`) for a public or reverse-proxy address such as `https://airqualitystation.mnet.menrath.net`. It is included in `/api/settings`, `/api/status`, and config export/import. When set, the E-Paper QR code and URL text use it; otherwise they fall back to `http://<ip>/`. Input must be empty or an `http`/`https` URL.
- **Digital Touch button:** The header shows a blue Touch pill on every tab. Firmware latches short presses (`press_count` / `last_press_ms` on `GET /api/touch`) so the UI can poll every 400 ms and flash green for 1 s. A held GPIO3 press keeps the pill green. `POST /api/touch/press` (Basic Auth when enabled) performs only the short-press action and never the 10 s Wi-Fi reset. Touch stays ignored during OTA; hardware presses still wait for the GPIO3 arming idle period.
- **IPv6 dual-stack:** STA can run IPv6 `off` / `auto` (SLAAC, default) / `static`. Static address, prefix, optional gateway, and optional DNS persist in NVS (`ipv6_mode`, `ipv6_addr`, `ipv6_prefix`, `ipv6_gw`, `ipv6_dns`) and in config export/import. Static addresses are applied with `esp_netif_add_ip6_address()`. The AP portal stays IPv4. IPv4 DHCP/static is unchanged.
- **IPv4 preference:** Arduino Core 3.3.13 `hostByName()` prefers AAAA when a global or ULA IPv6 address exists. On a ULA-only LAN that hangs GitHub, NTP, MQTT hostnames, and webhooks. Firmware now resolves internet names to IPv4 first and uses IPv6 only for IPv6 literals or names with no A record.
- **HTTP / mDNS / MQTT / webhook IPv6:** Core 3.3.13 `WebServer` already binds dual-stack `::`, so `http://[fd00:…]/` works alongside IPv4. mDNS enables and announces IPv6 on STA. MQTT accepts IPv6 literals; webhook URLs accept bracketed IPv6 hosts. `/api/status` `ipv6`, the Settings network card, and the E-Paper device-info page list link-local, ULA/global, and static addresses.
- **Docs:** README adds a Networking section covering IPv6, IPv4 preference, Nginx Proxy Manager (`client_max_body_size 8m;`, IPv4 upstream, WebUI URL), System Info, and the digital Touch button.
- Firmware version is now `2.5.0`. WebFlasher images and `manifest.json` are updated accordingly.

## [2.4.0] (2026-12-22)
- **Larger info buttons:** AirQuality and Thresholds `(i)` buttons are 22×22 px with a crisp circular border and a bold centered 13 px `i`, so they are easier to tap on phones.
- **Thresholds layout:** `Min` / `Max` headers share the same compact CSS grid as the value rows (`46px 112px 112px`, 10 px gap) so each header sits directly above its input. Single-threshold VOC, NOx, and PM cards still omit the unused `Max` header. Cards use tighter `12px 14px` padding in a `repeat(auto-fill, minmax(290px, 1fr))` grid. **Save Thresholds** and **Reset to Recommended Defaults** sit in their own vertically stacked action card.
- **Custom device name:** Settings persist `device_name` (default `AirQuality Station`, NVS key `dev_name`) and expose it on `GET/POST /api/settings`, `GET /api/status`, and JSON config export/import. The WebUI title and header, e-paper top-left header (truncated so it never overlaps the clock or Wi-Fi icon), Home Assistant MQTT discovery device name, HTTP Basic Auth realm, and mDNS hostname (lowercase hyphenated slug, falling back to `airquality-station`) all follow this name. Changing the name republishes MQTT discovery and restarts mDNS.
- **WebUI Security:** The card shows whether password protection is **Active** / **Off** (`Aktiv` / `Aus`). The **Disable password protection** checkbox appears only when a password is set and renders as a real checkbox.
- **Factory reset:** Settings adds a danger **Factory Reset (incl. Wi-Fi)** / **Auf Werkseinstellungen zurücksetzen** card. A confirmation dialog warns that all settings including Wi-Fi credentials will be erased. `POST /api/factory-reset` (Basic Auth when enabled) clears the NVS settings namespace, erases Wi-Fi credentials with `WiFi.disconnect(true, true)`, returns `{"ok":true,"rebooting":true}`, and reboots into AP setup mode after ~500 ms.
- **Header status:** MQTT and Webhook badges stay hidden while disabled or healthy and appear in red only on an actual error. The Wi-Fi text pill is replaced by an Apple/iOS-style SVG fan icon (green when connected, red with a slash when disconnected) whose `title` shows SSID and RSSI. The IP address is removed from the top-right header.
- Firmware version is now `2.4.0`. WebFlasher images and `manifest.json` are updated accordingly.

## [2.3.1] (2026-12-22)
- **Thresholds tab:** The Hysteresis `(i)` button now matches the AirQuality info buttons: an 18×18 px circular icon that opens the same floating popover on hover or tap. VOC, NOx, PM1.0, PM2.5, PM4.0, and PM10 rows omit the unused `Max` column header. Each value row shows the metric unit (`°C`/`°F`, `%`, `Idx`, `µg/m³`) beside compact 90 px inputs that keep `font-size: 16px` so iOS Safari does not auto-zoom.
- **AirQuality cards:** Headings are **Temperature** / **Temperatur**, **VOC**, and **NOx**, drawn in white at 18 px / 700 weight. The OK / Info / Warn badge sits in a flex header on the top-right at 13 px with 4×12 px padding, so it no longer overlaps card text. Info `(i)` icons are 18×18 px. The old `last 10 min · Info … · Warn …` subtitle is gone; each metric popover now includes the live Info and Warn thresholds (Temperature converted to °F when selected, EN/DE). The `Min · Max · Avg` / `Ø` stats row stays on the card. **CSV 24h** moved to a **History Export** / **Verlaufsdaten-Export** card on Settings.
- **Overall air quality timeline:** The Overall Air Quality Status card now includes a client-side step chart of OK / Info / Warn across the selected `1 h` / `6 h` / `24 h` window. Each `/api/history` sample is scored in the browser from the eight metrics against the active thresholds (Warn if any metric exceeds Warn, else Info if any metric exceeds Info, else OK), so the ESP32 history format stays unchanged. The chart uses green / amber / red segments, OK/Info/Warn guide lines, the same zoomed X-axis as the metric charts, and a hover/touch tooltip with date/time, status, and the metric(s) that caused Info or Warn. The gap between this status card and **Derived Climate** is increased to 22 px.
- **Settings GitHub OTA:** Opening Settings automatically runs `POST /api/ota/check` unless a check or install is already running. `otaRequestInstall()` now records a specific `g_status.error` when Wi-Fi is down, an update is already running, a check is still in progress, no newer release is known, or the `firmware.ota.bin` URL is missing. `POST /api/ota/install` returns that reason in JSON, `GET /api/status` exposes it as `ota.error` / `ota.message`, and the Firmware Update card shows every OTA error in red. Flash failures include `Update.errorString()`. The **Current Version** line is 13 px muted text.
- **E-paper Wi-Fi icon:** The top-right header now draws an Apple / iOS-style upward Wi-Fi fan: a filled origin dot, three 2 px concentric arcs spanning about 90° (`|dx| <= |dy|`, `dy < 0`), and RSSI bars that light 1–3 arcs. When Wi-Fi is disconnected, all three arcs stay visible with a 2 px diagonal slash. The icon stays centered at `x = 378` with clearance from the warning triangle and update icon.
- Firmware version is now `2.3.1`. WebFlasher images and `manifest.json` are updated accordingly.

## [2.3.0] (2026-12-22) – Fast boot, derived climate, overall status, and chart zoom
- **Fast boot to dashboard:** The first SEN55 read now runs immediately in `loop()`, and the e-paper leaves `Booting...` as soon as readings are valid or 5 s after `setup()` finishes. The normal 60 s refresh cadence continues afterwards, cutting the previous ~60 s boot screen down to about 5–8 s.
- **Dew point and absolute humidity:** Firmware computes dew point (°C, Magnus formula) and absolute humidity (g/m³) from live temperature and relative humidity. Both values are exposed on `GET /api/status` (1 decimal, `null` when readings are invalid) and in Home Assistant MQTT Auto-Discovery. Dew point stays in °C on the API and MQTT for Homey Pro and Home Assistant. The AirQuality tab shows a **Derived Climate** / **Berechnete Raumluft-Werte** strip with Dew Point / Taupunkt (converted to °F when `temp_unit` is `F`) and Absolute Humidity / Absolute Feuchte, each with an EN/DE `(i)` popover.
- **Overall air quality status:** Warn `alerts` stay unchanged. Firmware now also tracks Info-level `info_alerts` with the same hysteresis and publishes `overall_status` (`ok` / `info` / `warn`) on `/api/status` and as the Home Assistant `air_quality_status` MQTT sensor. The AirQuality tab shows a green / amber / red overall-status banner in English and German.
- **Chart zoom and Min/Max/Avg:** The AirQuality tab adds a `1 h` | `6 h` | `24 h` zoom selector (default `24 h`, remembered in `localStorage`). Charts, X-axis ticks, and subtitles follow the selected window. Each of the eight metric cards shows `Min · Max · Avg` (`Ø` in German) for the visible window, with temperature converted to °F when selected.
- **Device info page layout:** The e-paper Device info QR code no longer overlaps `Name`, `SSID`, `IP`, `MAC`, or `MQTT`. The QR sits at the top-right at scale 3, short rows stay in the left column beside it, longer rows use the full width below the QR, and values that would overflow their column are truncated with `...`.
- Firmware version is now `2.3.0`. WebFlasher images and `manifest.json` are updated accordingly.

## [2.2.2] (2026-12-22) – Language, temperature units, and larger AirQuality charts
- **False GPIO3 Wi-Fi reset after OTA:** After a GitHub OTA reboot the e-paper could show **Wi-Fi cleared** because a floating or stuck-HIGH GPIO3 looked like a 10 s long-press. Touch now uses `INPUT_PULLDOWN`, stays disarmed until GPIO3 is idle (`LOW`) for 1000 ms after boot, and ignores presses while OTA is in progress. Only a real 10 s hold still calls `wifiForgetAndStartAp()`.
- **OTA settings preservation and STA reconnect:** GitHub OTA and manual `/update` now disconnect STA with `WiFi.disconnect(false, false)`, flush history, and reboot without touching NVS. `Update.begin()` / `Update.end(true)` write only the inactive OTA app slot. After reboot the station retries STA up to 3 times before AP fallback, then keeps retrying STA every 60 s in `WIFI_AP_STA` and shuts the AP down once LAN reconnects. Blank password fields no longer wipe Wi-Fi, MQTT, or WebUI secrets; WebUI auth is cleared only with the explicit disable flag. Every `Settings` field, including `ui_lang` and `temp_unit`, is stored under NVS keys of 15 characters or fewer and restored on boot.
- **Language and units:** Settings now persist `ui_lang` (`en` / `de`) and `temp_unit` (`C` / `F`) in NVS. Both fields are exposed on `GET/POST /api/settings`, `GET /api/status`, and JSON config export/import. The Settings tab adds a **Language & Units** / **Sprache & Einheiten** card. Saving updates the WebUI immediately and refreshes the e-paper.
- **Display conversion only:** Sensor readings, history samples, NVS thresholds, MQTT payloads, and `/api/status` / `/api/history` numeric temperature fields stay in °C so Homey Pro and Home Assistant MQTT remain backwards-compatible. The WebUI converts current temperature, the 24 h curve, Y-axis labels, hover tooltips, Info/Warn lines, the Optimal pill, and Thresholds Min/Max inputs when `temp_unit` is `F`, then converts those inputs back to °C on save. The e-paper dashboard converts the live Temp value and draws `°C` or `°F` while keeping the `Temp` and `RH` labels.
- **English / German WebUI:** Navigation, headings, buttons, form labels, status messages, chart subtitles (`last 24 h` / `letzte 24 h`, `Now` / `Jetzt`), hover date/time (`2026-12-22, 08:42` / `22.12.2026, 08:42 Uhr`), the Hysteresis `(i)` explanation, and all eight metric `(i)` popovers follow `ui_lang`. `Temp`, `RH` / `Humidity`, `VOC Index`, `NOx Index`, `PM1.0`, `PM2.5`, `PM4.0`, and `PM10` stay the same in both languages.
- **AirQuality charts:** `main` is widened to `1440px` with a 2-column desktop grid that collapses below `900px`. Each 24 h chart is `200px` tall, with four horizontal gridlines, Y-axis labels, a blue area fill, and Info/Warn dashed threshold lines. The X-axis scales to the available history span (`last 30 min` / `letzte 30 Min.` through `24 h`). Samples recorded before NTP sync fall back to relative ticks and tooltip times. Mouse hover and touch show a crosshair, glowing point, and tooltip with date, time, value, unit, and OK/Info/Warn status.
- **Metric info:** Each AirQuality card title has a circular `(i)` button. Hover or tap opens a compact popover for that metric in the selected language.
- **Thresholds layout:** Hysteresis (%) and its `(i)` explanation sit in their own card in the thresholds grid, matching the eight metric cards. **Save Thresholds** and **Reset to Recommended Defaults**, plus `#thMsg`, sit under the grid, with each button capped at one card width. Input IDs and `font-size: 16px` are unchanged.
- **Touch Button diagnostic:** Settings now shows a live **Touch Button (GPIO3)** / **Touch-Button (GPIO3)** pill. `GET /api/touch` returns `pressed`, `raw`, and `armed`. The pill turns green for **Pressed** / **Gedrückt**, stays grey for **Idle** / **Nicht gedrückt**, and shows the raw `HIGH`/`LOW` level plus `(not armed)` when GPIO3 has been stuck HIGH since boot. The WebUI polls this endpoint every 500 ms only while Settings is visible and updates only that pill.
- Firmware version is now `2.2.2`. WebFlasher images and `manifest.json` are updated accordingly.

## [2.2.1] (2026-12-22) – Thresholds tab layout and SSID pre-fill
- **Thresholds tab layout:** The eight metric cards now sit in a responsive CSS grid (`repeat(auto-fit, minmax(280px, 1fr))`) with a header name plus unit badge and a read-only Optimal pill. Temperature, Humidity, and PM cards keep physical units (`°C`, `%`, `µg/m³`). VOC Index and NOx Index show the `1–500` scale badge instead of a redundant `Index` label. Temperature and Humidity use an aligned Min/Max matrix so Info and Warn each occupy one horizontal row; VOC, NOx, and PM cards use a Max-only matrix. Input IDs are unchanged, and every field keeps `font-size: 16px` so iOS Safari does not auto-zoom.
- **Thresholds actions:** Hysteresis (%), Save Thresholds, Reset to Recommended Defaults, and the `#thMsg` status line sit together in a full-width action bar under the metric cards.
- **Hysteresis info:** A circular `(i)` button next to the Hysteresis (%) label toggles an inline explanation of how hysteresis prevents alert flicker. The panel opens on tap or click, so it works on iPhone and desktop without a hover-only tooltip.
- **Full WebUI SSID pre-fill:** In `INDEX_HTML` `fillSsidSel()`, an empty `#wifi_ssid` now copies the first scanned network into the username field (without calling `.focus()`), matching the captive portal so iOS does not see a blank username above the password field during AP setup.
- **E-paper units:** PM1.0, PM2.5, PM4.0, and PM10 now show a compact `µg/m³` after the value (`µ` with descender, `g/m`, and a superscript `3`). VOC and NOx show compact `Idx` so the Sensirion 1–500 index is distinct from physical units. Temperature (`°C`) and humidity (`%`) stay unchanged. Unit placement still follows `getTextBounds` and stays left of the sparkline at `kGraphOriginX`, including inverted alert pills.
- Firmware version is now `2.2.1`. WebFlasher images and `manifest.json` are updated accordingly.

## [2.2.0] (2026-12-22) – Info/Warn thresholds, complete WebUI units, and stable editing tabs
- **Three-tab WebUI:** Navigation is now `AirQuality` | `Thresholds` | `Settings`. Threshold editing moved out of Settings into a dedicated Thresholds tab.
- **Editing-tab stability:** Background `loadStatus()` and `loadHistory()` polling pause completely while either Thresholds or Settings is active, so timers no longer mutate those forms, steal focus, or jump the page. Returning to AirQuality immediately refreshes live values. `loadHistory()` still rebuilds cards only while AirQuality is visible.
- **Header Wi-Fi status:** `#wifiPill` shows `Wi-Fi: <ssid> (<rssi> dBm)` when connected (green), `AP: AirQuality-Station` in AP mode (blue), and `Wi-Fi: Offline` when disconnected (red). The pill stays prominent at the top of the header on desktop and mobile.
- **Complete units:** AirQuality cards and Thresholds rows show `°C`, `%`, `Index` (VOC/NOx scale `1–500`), and `µg/m³` for PM1.0/PM2.5/PM4.0/PM10.
- **Two-level thresholds:** Each metric has a read-only Optimal suggestion plus editable Info and Warn thresholds. Defaults: Info temp `18–24 °C`, humidity `35–60 %`, VOC `150`, NOx `20`, PM `10/15/25/45`; Warn temp `16–26 °C`, humidity `30–65 %`, VOC `250`, NOx `50`, PM `25/35/50/75`. Hysteresis remains editable, with Save Thresholds and Reset to Recommended Defaults.
- **WebUI badges and charts:** Cards show OK (green), Info (amber), or Warn (red). Sparklines draw Info lines in amber dashed (`#f59e0b`) and Warn lines in red dashed (`#ef4444`).
- **API / NVS compatibility:** Info thresholds (`temp_info_min`, `temp_info_max`, `humidity_info_min`, `humidity_info_max`, `voc_info_max`, `nox_info_max`, `pm1_info_max`, `pm25_info_max`, `pm4_info_max`, `pm10_info_max`) are stored in NVS and exposed on `/api/settings`, `/api/status` `thresholds`, and config export/import. Existing Warn field names and `alerts` booleans stay backwards-compatible for Homey Pro and MQTT. E-paper alerts remain Warn-based.
- **Captive portal iOS tip:** The Wi-Fi setup hint now tells iOS users to copy the Wi-Fi password from their password manager and paste it, because AutoFill is blocked on local `http://` setup pages.
- Firmware version is now `2.2.0`. WebFlasher images and `manifest.json` are updated accordingly.

## [2.1.2] (2026-12-22) – iOS WebUI focus/zoom fix and e-paper header restore
- **iOS Safari auto-zoom:** Full WebUI (`/?full=1`) and captive-portal inputs, selects, and buttons now use `font-size: 16px` plus `touch-action: manipulation`, so focusing a field no longer zooms the page.
- **No forced SSID focus:** Selecting Manual SSID no longer calls `.focus()` on the SSID field in either the full WebUI or the Wi-Fi setup portal.
- **Settings-tab DOM stability:** The 5-second status poll rebuilds AirQuality cards only while that tab is visible, writes header/Settings text only when values change, and leaves a focused input untouched. Wi-Fi scan runs once when Settings is first opened.
- **Captive portal usability:** Password field has a Show/Hide toggle and a one-line hint to open `http://192.168.4.1` in Safari for iOS Password Manager AutoFill.
- **E-paper header:** Weekday and date are restored on the top-left (`Tue  22 Dec 2026`). The threshold warning `!` triangle moves to the top-right, immediately left of the Wi-Fi icon (and left of the update icon when both are shown), without overlapping the centered `HH:MM` clock.
- **E-paper units:** Each metric unit is drawn immediately after the measured value width (`getTextBounds`) with 6 px spacing. Temperature uses a drawn degree ring plus `C` (`°C`) because FreeSansBold9pt7b is Adafruit GFX 7-bit ASCII and has no degree glyph. Alert pills keep framing the value, with the unit placed after the pill padding.
- **WebFlasher header:** `Firmware v2.1.2` now sits under the tagline as a muted-blue badge. The bottom version footer is removed.
- Firmware version is now `2.1.2`. WebFlasher images and `manifest.json` are updated accordingly.

## v2.1.1 (2026-12-22) – iPhone AP stability and lightweight Wi-Fi setup portal
- **iPhone captive-portal disconnect fix:** `GET /api/wifi/scan` no longer runs a blocking `WiFi.scanNetworks()` inside the WebServer handler. Before `AirQuality-Station` starts, the firmware briefly uses `WIFI_STA`, caches a deduplicated RSSI-sorted scan in `g_scan_cache[2048]`, then brings up AP+STA. Default scan requests return that cache immediately with no radio channel hopping.
- **Non-blocking rescan:** `GET /api/wifi/scan?rescan=1` starts `WiFi.scanNetworks(true, false, false, 120)` so SoftAP stays alive. Clients poll `GET /api/wifi/scan?status=1` for `{"scanning":bool,"networks":[...]}` until the async scan finishes.
- **Dedicated Wi-Fi setup page:** In AP / captive-portal mode, `GET /` and `GET /hotspot-detect.html` serve a compact `PORTAL_HTML` Wi-Fi-only page (SSID dropdown, Rescan, Vaultwarden/iOS-friendly username/password fields, Save & Connect, success/failure banners). Captive responses send `Cache-Control: no-store`. The full two-tab WebUI remains available at `/?full=1` and is still the default page on LAN.
- **loopTask stack safety:** `handleStatus()` JSON/OTA buffers and the Wi-Fi scan cache / `ScanNet` array are now `static`, keeping large allocations off the 8 KB loop stack.
- **WebUI fixes:** High-threshold alerts now trigger when `v > th[m.hi]`. The full WebUI no longer calls `scanWifi()` on page load; it scans only when the Settings tab is opened or Rescan is clicked.
- Firmware version is now `2.1.1`. WebFlasher images and `manifest.json` are updated accordingly.

## v2.1.0 (2026-12-22) – Captive portal feedback, e-paper alerts, graphical WebUI
- **Wi-Fi setup:** `GET /api/wifi/scan` returns deduplicated 2.4 GHz networks sorted by RSSI. Captive portal and Settings use an SSID dropdown with signal/lock indicators, Rescan, and a Manual SSID field. Wi-Fi forms use `autocomplete="username"` / `current-password` for iOS and Vaultwarden/Bitwarden.
- **AP+STA connection test:** Saving Wi-Fi in AP mode keeps `AirQuality-Station` up (`WIFI_AP_STA`) while STA connects for ~15 s. `GET /api/wifi/status` reports `idle` / `connecting` / `connected` / `failed`, LAN IP, and a human-readable reason. Success shows the LAN IP and mDNS link, then shuts the AP down after ~6 s. Failure keeps the AP running so typos can be corrected immediately.
- **E-paper dashboard:** Header shows only `HH:MM` aligned with the 24 h graphs (`x = 200`), a Wi-Fi signal icon, and a warning triangle when any reading is outside its threshold. Footer version/trend text is removed. Out-of-range metric values are drawn as inverted black pills.
- **Configurable thresholds** persisted in NVS with the original YAML defaults (`temp 19–22 °C`, `humidity 40–60 %`, `VOC 400`, `NOx 40`, `PM1/2.5/4/10 10/15/25/40`) and exposed on `/api/status` and `/api/settings`. `/api/status` and `/api/history` remain backwards-compatible with the Homey Pro app.
- **WebUI:** Self-contained dark two-tab UI (`AirQuality` / `Settings`) with live sensor cards, 24 h SVG trends and dashed threshold lines, plus Settings cards for thresholds, Wi-Fi, DHCP/static IP, optional HTTP Basic Auth, MQTT, webhook, display calibration, and OTA. The Firmware Update card shows the installed version (`Current Version: v2.1.0`) above the upload control. Homey continues to use unauthenticated `GET /api/status`, `GET /api/history`, and `POST /api/refresh`.
- **GitHub Release OTA:** Background checker queries `releases/latest` 30 s after STA connect and every 6 h, compares semver, and exposes `POST /api/ota/check`, `POST /api/ota/install`, plus an `ota` object on `/api/status`. The e-paper header shows an update icon left of the Wi-Fi icon when a newer release is available. Settings can check GitHub, show the new version, install with a live progress bar, and still accept a manual `firmware.ota.bin` upload.
- **SEN55 fan cleaning:** `POST /api/sen55/clean` starts `startFanCleaning()`. Settings expose an On/Off **automatic fan cleaning** toggle (`fan_auto_clean`, default on) applied with `setFanAutoCleaningInterval(enabled ? 604800 : 0)` on boot and whenever settings are saved, plus a **Clean SEN55 Fan Now** button.
- **Touch gestures:** Short press opens the 15 s device-info page with a WebUI QR code. Holding GPIO3 for 10 s clears Wi-Fi credentials, starts the `AirQuality-Station` captive portal, and shows a confirmation on the e-paper.
- **Threshold hysteresis:** Configurable `hysteresis_pct` (default 2.0 %) keeps alerts, the warning triangle, and inverted pills from flickering at the boundary. `/api/status` now includes `alerts` and `thresholds` objects while keeping all v2.0.0 fields.
- **Backup and export:** `GET /api/config/export`, `POST /api/config/import`, and `GET /api/history.csv`, with matching WebUI buttons. Config export omits secrets.
- Firmware version is now `2.1.0`. WebFlasher images and `manifest.json` are updated accordingly.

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
