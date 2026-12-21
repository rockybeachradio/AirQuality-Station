#include "epaper.h"

#include <GxEPD2_BW.h>
#include <SPI.h>
#include <esp_task_wdt.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <gdey/GxEPD2_420_GDEY042T81.h>
#include <math.h>
#include <string.h>

#include "config.h"
#include "history.h"
#include "settings.h"
#include "wifi_portal.h"

static GxEPD2_BW<GxEPD2_420_GDEY042T81, GxEPD2_420_GDEY042T81::HEIGHT> g_display(
    GxEPD2_420_GDEY042T81(kPinEpdCs, kPinEpdDc, kPinEpdReset, kPinEpdBusy));

static QueueHandle_t g_queue = nullptr;
static TaskHandle_t g_task = nullptr;
static volatile bool g_busy = false;
static uint16_t g_partial_count = 0;

struct DisplayRequest {
  DisplayPage page;
  bool full;
};

static void feedWdt() { esp_task_wdt_reset(); }

static void formatValue(char *buf, size_t len, float v, int decimals) {
  if (isnan(v)) {
    snprintf(buf, len, "--");
    return;
  }
  if (decimals <= 0) {
    snprintf(buf, len, "%.0f", v);
  } else {
    snprintf(buf, len, "%.1f", v);
  }
}

static void drawSparkline(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t channel) {
  g_display.drawRect(x, y, w, h, GxEPD_BLACK);
  float series[240];
  uint16_t n = 0;
  historyCopySeries(channel, series, 240, n);
  if (n < 2) {
    return;
  }

  float vmin = NAN;
  float vmax = NAN;
  for (uint16_t i = 0; i < n; i++) {
    if (isnan(series[i])) {
      continue;
    }
    if (isnan(vmin) || series[i] < vmin) {
      vmin = series[i];
    }
    if (isnan(vmax) || series[i] > vmax) {
      vmax = series[i];
    }
  }
  if (isnan(vmin) || isnan(vmax)) {
    return;
  }
  if (fabsf(vmax - vmin) < 0.1f) {
    vmax = vmin + 0.1f;
  }

  int16_t prev_x = -1;
  int16_t prev_y = -1;
  for (uint16_t i = 0; i < n; i++) {
    if (isnan(series[i])) {
      prev_x = -1;
      continue;
    }
    int16_t px = x + 1 + (int16_t)((int32_t)i * (w - 3) / (n - 1));
    float norm = (series[i] - vmin) / (vmax - vmin);
    int16_t py = y + h - 2 - (int16_t)(norm * (h - 3));
    if (prev_x >= 0) {
      g_display.drawLine(prev_x, prev_y, px, py, GxEPD_BLACK);
    }
    prev_x = px;
    prev_y = py;
  }
}

static void drawMetricRow(int16_t y, const char *label, float value, int decimals, const char *unit,
                          uint8_t channel) {
  char val[16];
  formatValue(val, sizeof(val), value, decimals);
  g_display.setFont(&FreeSansBold9pt7b);
  g_display.setCursor(6, y + 16);
  g_display.print(label);
  g_display.setCursor(78, y + 16);
  g_display.print(val);
  if (unit && unit[0]) {
    g_display.setCursor(128, y + 16);
    g_display.print(unit);
  }
  drawSparkline(200, y, 194, 26, channel);
}

static void renderDashboard(const AppState &st) {
  char line[kLineBufBytes];
  g_display.fillScreen(GxEPD_WHITE);
  g_display.setTextColor(GxEPD_BLACK);

  wifiFormatTime(line, sizeof(line), "%a  %d %b %Y");
  g_display.setFont(&FreeSansBold9pt7b);
  g_display.setCursor(8, 16);
  g_display.print(line[0] ? line : "Waiting for NTP");

  wifiFormatTime(line, sizeof(line), "%H:%M");
  g_display.setFont(&FreeSansBold12pt7b);
  g_display.setCursor(8, 38);
  g_display.print(line[0] ? line : "--:--");

  g_display.setFont(&FreeSansBold9pt7b);
  snprintf(line, sizeof(line), "%s  %s", st.wifi_connected ? "WiFi" : "AP/offline",
           st.mqtt_connected ? "MQTT" : "");
  g_display.setCursor(250, 16);
  g_display.print(line);
  snprintf(line, sizeof(line), "%s", st.ip);
  g_display.setCursor(250, 34);
  g_display.print(line);

  const SensorReadings &r = st.readings;
  drawMetricRow(48, "Temp", r.temperature, 1, "C", 5);
  drawMetricRow(78, "RH", r.humidity, 0, "%", 4);
  drawMetricRow(108, "VOC", r.voc, 0, "", 6);
  drawMetricRow(138, "NOx", r.nox, 0, "", 7);
  drawMetricRow(168, "PM1.0", r.pm1, 1, "", 0);
  drawMetricRow(198, "PM2.5", r.pm25, 1, "", 1);
  drawMetricRow(228, "PM4.0", r.pm4, 1, "", 2);
  drawMetricRow(258, "PM10", r.pm10, 1, "", 3);

  g_display.setFont();
  g_display.setCursor(6, 292);
  snprintf(line, sizeof(line), "v%s   24h trend", kFirmwareVersion);
  g_display.print(line);
}

static void renderInfo(const AppState &st) {
  char line[kLineBufBytes];
  char uptime[32];
  uint32_t sec = (millis() - st.boot_ms) / 1000;
  uint32_t days = sec / 86400;
  sec %= 86400;
  uint32_t hours = sec / 3600;
  sec %= 3600;
  uint32_t minutes = sec / 60;
  sec %= 60;
  snprintf(uptime, sizeof(uptime), "%ud %02u:%02u:%02u", (unsigned)days, (unsigned)hours,
           (unsigned)minutes, (unsigned)sec);

  g_display.fillScreen(GxEPD_WHITE);
  g_display.setTextColor(GxEPD_BLACK);
  g_display.setFont(&FreeSansBold12pt7b);
  g_display.setCursor(10, 24);
  g_display.print("Device info");

  g_display.setFont(&FreeSansBold9pt7b);
  int16_t y = 50;
  auto row = [&](const char *k, const char *v) {
    g_display.setCursor(10, y);
    g_display.print(k);
    g_display.setCursor(140, y);
    g_display.print(v);
    y += 22;
  };

  row("Name", kHostname);
  row("Uptime", uptime);
  row("SSID", st.ssid[0] ? st.ssid : (wifiIsApMode() ? kApSsid : "-"));
  snprintf(line, sizeof(line), "%d dBm", (int)st.rssi);
  row("WiFi", st.wifi_connected ? line : "disconnected");
  row("IP", st.ip);
  row("MAC", st.mac);
  row("MQTT", st.mqtt_connected ? "connected" : "off / disconnected");
  snprintf(line, sizeof(line), "%.1f C", settingsTempOffset());
  row("Temp offset", line);
  snprintf(line, sizeof(line), "every %u updates", (unsigned)settingsFullRefreshEvery());
  row("Full refresh", line);
  snprintf(line, sizeof(line), "%s", kFirmwareVersion);
  row("Firmware", line);
  snprintf(line, sizeof(line), "%u samples", (unsigned)historyCount());
  row("History", line);
}

static void renderCentered(const char *title) {
  g_display.fillScreen(GxEPD_WHITE);
  g_display.setTextColor(GxEPD_BLACK);
  g_display.setFont(&FreeSansBold12pt7b);
  g_display.setCursor(40, 150);
  g_display.print(title);
}

static void renderPage(DisplayPage page, bool full) {
  AppState st = appStateSnapshot();
  feedWdt();

  uint8_t every = settingsFullRefreshEvery();
  bool do_full = full || appStateTakeFullRefresh() || g_partial_count == 0 ||
                 (every > 0 && g_partial_count >= every);

  if (do_full) {
    g_display.setFullWindow();
  } else {
    g_display.setPartialWindow(0, 0, g_display.width(), g_display.height());
  }

  g_display.firstPage();
  do {
    feedWdt();
    switch (page) {
      case DisplayPage::Boot:
        renderCentered("Booting ...");
        break;
      case DisplayPage::Dashboard:
        renderDashboard(st);
        break;
      case DisplayPage::DeviceInfo:
        renderInfo(st);
        break;
      case DisplayPage::Ota:
        renderCentered("OTA update in progress ...");
        break;
      case DisplayPage::OtaFailed:
        renderCentered("OTA failed.");
        break;
      case DisplayPage::Reboot:
        renderCentered("Rebooting ...");
        break;
    }
  } while (g_display.nextPage());

  if (do_full) {
    g_partial_count = 1;
  } else {
    g_partial_count++;
  }
  feedWdt();
}

static void displayTask(void *arg) {
  (void)arg;
  esp_task_wdt_add(NULL);
  DisplayRequest req{};
  for (;;) {
    if (xQueueReceive(g_queue, &req, pdMS_TO_TICKS(1000)) == pdTRUE) {
      // Coalesce queued requests: keep the latest
      DisplayRequest newer{};
      while (xQueueReceive(g_queue, &newer, 0) == pdTRUE) {
        req = newer;
      }
      AppState st = appStateSnapshot();
      if (st.ota_in_progress && req.page != DisplayPage::Ota && req.page != DisplayPage::OtaFailed &&
          req.page != DisplayPage::Reboot) {
        continue;
      }
      g_busy = true;
      renderPage(req.page, req.full);
      g_busy = false;
    }
    feedWdt();
  }
}

bool epaperBegin() {
  SPI.begin(kPinEpdClk, -1, kPinEpdMosi, kPinEpdCs);
  g_display.epd2.selectSPI(SPI, SPISettings(kEpdSpiHz, MSBFIRST, SPI_MODE0));
  // Waveshare boards need a short reset pulse
  g_display.init(115200, true, 2, false);
  g_display.setRotation(0);
  g_display.setTextColor(GxEPD_BLACK);
  g_queue = xQueueCreate(4, sizeof(DisplayRequest));
  return g_queue != nullptr;
}

void epaperStartTask() {
  xTaskCreate(displayTask, "epaper", kDisplayTaskStack, nullptr, kDisplayTaskPriority, &g_task);
  epaperRequest(DisplayPage::Boot, true);
}

void epaperRequest(DisplayPage page, bool full_refresh) {
  if (!g_queue) {
    return;
  }
  DisplayRequest req{page, full_refresh};
  xQueueSend(g_queue, &req, 0);
}

void epaperPauseForOta() {
  appStateSetOta(true);
  appStateSetPage(DisplayPage::Ota);
  epaperRequest(DisplayPage::Ota, true);
}

void epaperResumeAfterOtaFailure() {
  appStateSetOta(false);
  appStateSetPage(DisplayPage::OtaFailed);
  epaperRequest(DisplayPage::OtaFailed, true);
}

bool epaperBusy() { return g_busy; }
