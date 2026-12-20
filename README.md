# AirQuality Station (ESP32-C6 + SEN55 + Waveshare 4.2" E-Ink)

ESPHome-Konfiguration für eine Luftqualitätsstation auf Basis eines **ESP32-C6** (ESP-IDF), eines **Sensirion SEN55** Luftqualitätssensors und eines **Waveshare 4.2" V2 E-Paper-Displays** inkl. 24-Stunden-Verlaufsgraphen, Touch-Button, WebUI und konfigurierbarem HTTP-Auto-Update.

## Features

- **Sensorik (SEN55 über I²C):** Temperatur (inkl. einstellbarem WebUI-Offset), Luftfeuchtigkeit, VOC-Index, NOx-Index sowie Feinstaub PM1.0, PM2.5, PM4.0 und PM10.
- **24h-Verlaufsgraphen ohne Auto-Reboot:** Alle 8 Messkanäle werden 24 Stunden im RAM gehalten und auf dem E-Ink-Display dargestellt.
- **Stabiler E-Ink-Refresh (Fix gegen Einfrieren nach ~24 h):**
  - Einziger automatischer Refresh-Pfad über `interval: 60s` im `mode: single` (keine parallelen/gestapelten Refreshes durch Sensor-`on_value` oder SNTP).
  - Während OTA-Updates und Anzeige der Device-Info-Seite wird das 60s-Intervall automatisch pausiert.
  - Voll-Refresh standardmäßig alle 30 Updates (über die WebUI einstellbar).
- **WebUI & Home Assistant:** Integrierter Webserver (Version 3, Digest-Auth), Home-Assistant-API (`reboot_timeout: 0s`) und mDNS (`airquality-station.local`).
- **HTTP-Auto-Update mit konfigurierbarer URL in der WebUI:**
  - Automatische Update-Prüfung alle 6 Stunden per `manifest.json`.
  - Installation erfolgt bewusst erst per Klick in der WebUI oder in Home Assistant, damit die 24h-Graph-Historie im RAM nicht ungefragt gelöscht wird.

## Hardware & Pinout (ESP32-C6)

| Komponente | Bus / Funktion | ESP32-C6 GPIO |
|---|---|---|
| **SEN55** | I²C SDA / SCL | GPIO 18 / GPIO 19 (Adresse `0x69`) |
| **Waveshare 4.2" V2** | SPI CLK / MOSI | GPIO 6 / GPIO 7 |
| **Waveshare 4.2" V2** | CS / DC / RESET / BUSY | GPIO 10 / GPIO 4 / GPIO 5 / GPIO 11 |
| **Touch-Button** | Digital Input (Device-Info-Seite 15 s) | GPIO 2 |

## Einrichtung & Flashen

1. **Repository klonen:**
   ```bash
   git clone https://github.com/rockybeachradio/AirQuality-Station.git
   cd AirQuality-Station
   ```

2. **`secrets.yaml` lokal anpassen:**
   Die eingecheckte `secrets.yaml` enthält ausschließlich Platzhalter und **keine echten Zugangsdaten**. Trage dort deine eigenen Werte ein (WLAN-SSID/-Passwort, API-Encryption-Key via `openssl rand -base64 32`, OTA-Passwort, Fallback-AP, Webserver-Login).

   > **Tipp:** Damit deine echten Zugangsdaten später nicht versehentlich committet werden, markiere die Datei lokal nach dem Anpassen mit:
   > ```bash
   > git update-index --skip-worktree secrets.yaml
   > ```

3. **Kompilieren & Flashen (ESPHome Device Builder oder CLI):**
   ```bash
   esphome run airquality-station.yaml
   ```
   Getestet und fehlerfrei kompiliert mit **ESPHome 2026.12.1** (ESP-IDF 6.1.1).

## WebUI Auto-Update (konfigurierbare URL)

Im Bereich **Device settings** der WebUI stehen folgende Update-Steuerelemente zur Verfügung:

- **`Firmware Update URL`**: URL zur `manifest.json` (Standard: `https://github.com/rockybeachradio/AirQuality-Station/releases/latest/download/manifest.json`). Änderungen werden sofort im NVS-Flash gespeichert und live übernommen (`set_source_url`).
- **`Check for Update`**: Löst sofort eine manuelle Prüfung aus (zusätzlich zur automatischen 6h-Prüfung).
- **`Firmware Update`**: Zeigt aktuelle und verfügbare Version an und startet das OTA-Update per Klick.

### Hinweis zu privaten GitHub-Repositories

Da dieses Repository **privat** ist, kann der ESP32 die Dateien unter `github.com/.../releases/latest/download/manifest.json` **nicht ohne Authentifizierung** direkt von GitHub laden. Dafür ist die URL direkt in der WebUI änderbar:

- **Lokaler Webserver (empfohlen für rein lokales Netz):** Lege `manifest.json` und `firmware.ota.bin` aus dem GitHub-Release (oder deinem lokalen Build) auf einem internen HTTP/HTTPS-Server ab (z. B. Nginx/Caddy auf Proxmox/NAS) und trage in der WebUI z. B. `http://192.168.x.x/airquality/manifest.json` als **Firmware Update URL** ein. Da `manifest.json` den relativen Pfad `"path": "firmware.ota.bin"` nutzt, wird die Firmware automatisch aus demselben Verzeichnis geladen.
- **Öffentliches Release:** Falls das Repo später öffentlich gestellt wird, funktioniert die voreingestellte GitHub-Releases-URL direkt ohne Anpassung.

### Aufbau der `manifest.json`

```json
{
  "name": "AirQuality Station",
  "version": "1.2.0",
  "builds": [
    {
      "chipFamily": "ESP32-C6",
      "ota": {
        "path": "firmware.ota.bin",
        "md5": "<32-stelliger-md5-hash>",
        "summary": "Kurzbeschreibung des Releases"
      }
    }
  ]
}
```

## Weitere WebUI-Einstellungen

- **`Temperature offset (°C)`**: Feinkorrektur des SEN55-Temperaturwerts direkt in der WebUI (zusätzlich zur statischen Hardware-Kompensation).
- **`Full screen refresh every`**: Legt fest, nach wie vielen partiellen Updates ein Voll-Refresh gegen Ghosting erfolgt (Standard: `30`).
