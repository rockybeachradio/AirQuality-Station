#include "epaper.h"

#include <GxEPD2_BW.h>
#include <SPI.h>
#include <esp_task_wdt.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <gdey/GxEPD2_420_GDEY042T81.h>
#include <math.h>
#include <qrcode.h>
#include <stdlib.h>
#include <string.h>

#include "alerts.h"
#include "config.h"
#include "history.h"
#include "ota_updater.h"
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

static uint8_t g_qr_buf[256];

static void drawQr(int16_t x, int16_t y, int16_t scale, const char *text) {
  QRCode qrcode;
  int version = 3;
  while (version <= 6 && qrcode_initText(&qrcode, g_qr_buf, version, ECC_LOW, text) != 0) {
    version++;
  }
  if (version > 6) {
    return;
  }
  if (version > 3) {
    scale = 2;
  }
  int16_t dim = (int16_t)qrcode.size * scale;
  g_display.fillRect(x - 2, y - 2, dim + 4, dim + 4, GxEPD_WHITE);
  g_display.drawRect(x - 2, y - 2, dim + 4, dim + 4, GxEPD_BLACK);
  for (uint8_t qy = 0; qy < qrcode.size; qy++) {
    for (uint8_t qx = 0; qx < qrcode.size; qx++) {
      if (qrcode_getModule(&qrcode, qx, qy)) {
        g_display.fillRect(x + qx * scale, y + qy * scale, scale, scale, GxEPD_BLACK);
      }
    }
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

static void drawWarningTriangle(int16_t x, int16_t y) {
  g_display.fillTriangle(x + 9, y, x, y + 18, x + 18, y + 18, GxEPD_BLACK);
  g_display.fillTriangle(x + 9, y + 3, x + 3, y + 16, x + 15, y + 16, GxEPD_WHITE);
  g_display.setFont(&FreeSansBold9pt7b);
  g_display.setTextColor(GxEPD_BLACK);
  g_display.setCursor(x + 6, y + 15);
  g_display.print("!");
}

static void drawUpdateIcon(int16_t x, int16_t y) {
  g_display.drawRect(x, y + 12, 14, 6, GxEPD_BLACK);
  g_display.drawFastVLine(x + 6, y, 10, GxEPD_BLACK);
  g_display.drawFastVLine(x + 7, y, 10, GxEPD_BLACK);
  g_display.fillTriangle(x + 2, y + 8, x + 11, y + 8, x + 6, y + 14, GxEPD_BLACK);
}

static void drawWifiFanArc(int16_t cx, int16_t by, int16_t r_inner, int16_t r_outer) {
  const int16_t pad = r_outer + 1;
  for (int16_t y = (int16_t)(by - pad); y < by; y++) {
    for (int16_t x = (int16_t)(cx - pad); x <= (int16_t)(cx + pad); x++) {
      const int16_t dx = (int16_t)(x - cx);
      const int16_t dy = (int16_t)(y - by);
      if (dy >= 0 || abs(dx) > abs(dy)) {
        continue;
      }
      const float dist = sqrtf((float)dx * (float)dx + (float)dy * (float)dy);
      if (dist >= (float)r_inner - 0.35f && dist <= (float)r_outer + 0.35f) {
        g_display.drawPixel(x, y, GxEPD_BLACK);
      }
    }
  }
  // Rounded endcaps at ±45° so the 2 px fan stays crisp on 1-bit e-paper.
  const float mid = 0.5f * (float)(r_inner + r_outer);
  const float c = mid * 0.70710678f;
  g_display.fillCircle((int16_t)lroundf((float)cx - c), (int16_t)lroundf((float)by - c), 1,
                       GxEPD_BLACK);
  g_display.fillCircle((int16_t)lroundf((float)cx + c), (int16_t)lroundf((float)by - c), 1,
                       GxEPD_BLACK);
}

static void drawWifiIcon(int16_t cx, int16_t cy, bool connected, int8_t rssi) {
  const int16_t by = (int16_t)(cy + 11);
  g_display.fillCircle(cx, by, 2, GxEPD_BLACK);
  int bars = 0;
  if (connected) {
    if (rssi >= -55) {
      bars = 3;
    } else if (rssi >= -67) {
      bars = 2;
    } else {
      bars = 1;
    }
  } else {
    bars = 3;
  }
  if (bars >= 1) {
    drawWifiFanArc(cx, by, 6, 7);
  }
  if (bars >= 2) {
    drawWifiFanArc(cx, by, 10, 11);
  }
  if (bars >= 3) {
    drawWifiFanArc(cx, by, 14, 15);
  }
  if (!connected) {
    g_display.drawLine(cx - 9, by - 16, cx + 8, by + 1, GxEPD_BLACK);
    g_display.drawLine(cx - 8, by - 16, cx + 9, by + 1, GxEPD_BLACK);
  }
}

static void drawDegreeUnit(int16_t x, int16_t baseline, char unit_char, uint16_t color) {
  // FreeSansBold9pt7b is Adafruit GFX 7-bit ASCII and has no '°' glyph.
  g_display.drawCircle(x + 2, baseline - 11, 2, color);
  g_display.setTextColor(color);
  g_display.setCursor(x + 6, baseline);
  g_display.print(unit_char == 'F' ? "F" : "C");
}

// Compact 5x7-style units: FreeSansBold9pt7b has no µ/³, and the sparkline
// starts at kGraphOriginX. Default GFX font keeps PM/VOC/NOx labels inside
// the 122 px value column even for inverted pills such as "125.4".
static constexpr int16_t kUgPerM3Width = 31;
static constexpr int16_t kIdxWidth = 18;

static void drawMuGlyph(int16_t x, int16_t baseline, uint16_t color) {
  g_display.drawFastVLine(x, baseline - 7, 11, color);      // left stem + descender
  g_display.drawFastVLine(x + 1, baseline - 7, 11, color);
  g_display.drawFastVLine(x + 4, baseline - 7, 8, color);   // right stem
  g_display.drawFastVLine(x + 5, baseline - 7, 8, color);
  g_display.drawFastHLine(x, baseline, 6, color);
  g_display.drawPixel(x + 2, baseline - 1, color);
  g_display.drawPixel(x + 3, baseline - 1, color);
}

static void drawSuperscript3(int16_t x, int16_t top, uint16_t color) {
  g_display.drawFastHLine(x, top, 4, color);
  g_display.drawPixel(x + 3, top + 1, color);
  g_display.drawFastHLine(x + 1, top + 2, 3, color);
  g_display.drawPixel(x + 3, top + 3, color);
  g_display.drawFastHLine(x, top + 4, 4, color);
}

static void drawUgPerM3(int16_t x, int16_t baseline, uint16_t color) {
  drawMuGlyph(x, baseline, color);
  g_display.setFont(NULL);
  g_display.setTextSize(1);
  g_display.setTextColor(color);
  g_display.setCursor(x + 7, baseline - 7);
  g_display.print("g/m");
  drawSuperscript3(x + 26, baseline - 12, color);
  g_display.setFont(&FreeSansBold9pt7b);
}

static void drawIdx(int16_t x, int16_t baseline, uint16_t color) {
  g_display.setFont(NULL);
  g_display.setTextSize(1);
  g_display.setTextColor(color);
  g_display.setCursor(x, baseline - 7);
  g_display.print("Idx");
  g_display.setFont(&FreeSansBold9pt7b);
}

static int16_t unitWidth(const char *unit) {
  if (!unit || !unit[0]) {
    return 0;
  }
  if ((unit[0] == 'C' || unit[0] == 'F') && unit[1] == '\0') {
    return 16;  // degree ring + C/F
  }
  if (strcmp(unit, "ugm3") == 0) {
    return kUgPerM3Width;
  }
  if (strcmp(unit, "Idx") == 0) {
    return kIdxWidth;
  }
  int16_t x1 = 0;
  int16_t y1 = 0;
  uint16_t tw = 0;
  uint16_t th = 0;
  g_display.getTextBounds(unit, 0, 0, &x1, &y1, &tw, &th);
  return (int16_t)tw;
}

static void drawMetricRow(int16_t y, const char *label, float value, int decimals, const char *unit,
                          uint8_t channel, bool alert) {
  char val[16];
  formatValue(val, sizeof(val), value, decimals);
  g_display.setFont(&FreeSansBold9pt7b);
  g_display.setTextColor(GxEPD_BLACK);
  g_display.setCursor(6, y + 18);
  g_display.print(label);

  int16_t vx = 78;
  int16_t baseline = y + 18;
  int16_t x1 = 0;
  int16_t y1 = 0;
  uint16_t tw = 0;
  uint16_t th = 0;
  g_display.getTextBounds(val, vx, baseline, &x1, &y1, &tw, &th);

  const bool invert = alert && !isnan(value);
  if (invert) {
    g_display.fillRoundRect(x1 - 4, y1 - 2, tw + 8, th + 5, 3, GxEPD_BLACK);
    g_display.setTextColor(GxEPD_WHITE);
  }
  g_display.setCursor(vx, baseline);
  g_display.print(val);
  g_display.setTextColor(GxEPD_BLACK);

  if (unit && unit[0]) {
    // Keep 6 px after the value, and clear the alert pill's 4 px right padding.
    int16_t gap = invert ? 10 : 6;
    int16_t unit_x = x1 + (int16_t)tw + gap;
    const int16_t uw = unitWidth(unit);
    const int16_t max_right = kGraphOriginX - 3;
    if (unit_x + uw > max_right) {
      unit_x = max_right - uw;
      const int16_t min_x = x1 + (int16_t)tw + (invert ? 6 : 3);
      if (unit_x < min_x) {
        unit_x = min_x;
      }
    }
    if ((unit[0] == 'C' || unit[0] == 'F') && unit[1] == '\0') {
      drawDegreeUnit(unit_x, baseline, unit[0], GxEPD_BLACK);
    } else if (strcmp(unit, "ugm3") == 0) {
      drawUgPerM3(unit_x, baseline, GxEPD_BLACK);
    } else if (strcmp(unit, "Idx") == 0) {
      drawIdx(unit_x, baseline, GxEPD_BLACK);
    } else {
      g_display.setCursor(unit_x, baseline);
      g_display.print(unit);
    }
  }
  drawSparkline(kGraphOriginX, y, 194, 28, channel);
}

static void truncateToWidth(char *dst, size_t dst_len, const char *src, int16_t max_w);

static void renderDashboard(const AppState &st) {
  char line[kLineBufBytes];
  AlertFlags alerts = alertsSnapshot();
  g_display.fillScreen(GxEPD_WHITE);
  g_display.setTextColor(GxEPD_BLACK);

  const SensorReadings &r = st.readings;

  Settings dash_cfg = settingsGet();
  const char *header_name = dash_cfg.device_name[0] ? dash_cfg.device_name : kDefaultDeviceName;
  g_display.setFont(&FreeSansBold9pt7b);
  // Keep the custom name left of the centered clock and the top-right Wi-Fi icon.
  truncateToWidth(line, sizeof(line), header_name, (int16_t)(kGraphOriginX - 16));
  g_display.setCursor(8, 16);
  g_display.print(line);

  wifiFormatTime(line, sizeof(line), "%H:%M");
  g_display.setFont(&FreeSansBold12pt7b);
  g_display.setCursor(kGraphOriginX, 22);
  g_display.print(line[0] ? line : "--:--");

  // Top-right: optional update icon, warning triangle, then Wi-Fi.
  // Wi-Fi fan is centered at x=378 (~24 px wide, ~18 px tall). Keep an 8 px gap.
  int16_t icon_x = 338;
  if (r.valid && alerts.any) {
    drawWarningTriangle(icon_x, 4);
    icon_x -= 24;
  }
  if (otaUpdateAvailable()) {
    drawUpdateIcon(icon_x, 4);
  }
  drawWifiIcon(378, 8, st.wifi_connected, st.rssi);

  const int16_t row0 = 32;
  const int16_t row_h = 33;
  const bool fahrenheit = settingsGet().temp_unit[0] == 'F';
  const float temp_shown =
      fahrenheit ? (r.temperature * 9.0f / 5.0f + 32.0f) : r.temperature;
  drawMetricRow(row0 + 0 * row_h, "Temp", temp_shown, 1, fahrenheit ? "F" : "C", 5, alerts.temp);
  drawMetricRow(row0 + 1 * row_h, "RH", r.humidity, 0, "%", 4, alerts.humidity);
  drawMetricRow(row0 + 2 * row_h, "VOC", r.voc, 0, "Idx", 6, alerts.voc);
  drawMetricRow(row0 + 3 * row_h, "NOx", r.nox, 0, "Idx", 7, alerts.nox);
  drawMetricRow(row0 + 4 * row_h, "PM1.0", r.pm1, 1, "ugm3", 0, alerts.pm1);
  drawMetricRow(row0 + 5 * row_h, "PM2.5", r.pm25, 1, "ugm3", 1, alerts.pm25);
  drawMetricRow(row0 + 6 * row_h, "PM4.0", r.pm4, 1, "ugm3", 2, alerts.pm4);
  drawMetricRow(row0 + 7 * row_h, "PM10", r.pm10, 1, "ugm3", 3, alerts.pm10);
}

static void truncateToWidth(char *dst, size_t dst_len, const char *src, int16_t max_w) {
  if (!dst || dst_len == 0) {
    return;
  }
  if (!src) {
    src = "";
  }
  strncpy(dst, src, dst_len - 1);
  dst[dst_len - 1] = '\0';
  int16_t x1 = 0;
  int16_t y1 = 0;
  uint16_t tw = 0;
  uint16_t th = 0;
  g_display.getTextBounds(dst, 0, 0, &x1, &y1, &tw, &th);
  if ((int16_t)tw <= max_w) {
    return;
  }
  size_t n = strlen(dst);
  while (n > 0) {
    n--;
    dst[n] = '\0';
    char trial[kLineBufBytes];
    snprintf(trial, sizeof(trial), "%s...", dst);
    g_display.getTextBounds(trial, 0, 0, &x1, &y1, &tw, &th);
    if ((int16_t)tw <= max_w) {
      strncpy(dst, trial, dst_len - 1);
      dst[dst_len - 1] = '\0';
      return;
    }
  }
  strncpy(dst, "...", dst_len - 1);
  dst[dst_len - 1] = '\0';
}

static void renderInfo(const AppState &st) {
  char line[kLineBufBytes];
  char shown[kLineBufBytes];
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

  // QR version 3 is 29 modules. scale 3 => 87 px, plus the 2 px quiet border on
  // each side drawn by drawQr(). Keep the left text column strictly left of x=282.
  const int16_t qr_x = 294;
  const int16_t qr_y = 34;
  const int16_t qr_scale = 3;
  const int16_t value_x = 102;
  const int16_t short_right = 281;
  const int16_t full_right = 390;

  g_display.setFont(&FreeSansBold9pt7b);
  auto drawRow = [&](int16_t y, const char *k, const char *v, int16_t right_edge) {
    g_display.setCursor(10, y);
    g_display.print(k);
    truncateToWidth(shown, sizeof(shown), v, (int16_t)(right_edge - value_x));
    g_display.setCursor(value_x, y);
    g_display.print(shown);
  };

  snprintf(line, sizeof(line), "%s", kFirmwareVersion);
  drawRow(50, "Firmware", line, short_right);
  drawRow(72, "Uptime", uptime, short_right);
  snprintf(line, sizeof(line), "%d dBm", (int)st.rssi);
  drawRow(94, "WiFi", st.wifi_connected ? line : "disconnected", short_right);
  snprintf(line, sizeof(line), "%.1f C", settingsTempOffset());
  drawRow(116, "Offset", line, short_right);
  snprintf(line, sizeof(line), "%u samples", (unsigned)historyCount());
  drawRow(138, "History", line, short_right);

  Settings info_cfg = settingsGet();
  drawRow(156, "Name", info_cfg.device_name[0] ? info_cfg.device_name : kDefaultDeviceName, full_right);
  drawRow(178, "SSID", st.ssid[0] ? st.ssid : (wifiIsApMode() ? kApSsid : "-"), full_right);
  drawRow(196, "IP", st.ip, full_right);
  char ipv6[48];
  wifiIpv6Summary(ipv6, sizeof(ipv6));
  drawRow(214, "IPv6", ipv6[0] ? ipv6 : "-", full_right);
  drawRow(232, "MAC", st.mac, full_right);
  drawRow(250, "MQTT", st.mqtt_connected ? "connected" : "off / disconnected", full_right);

  char url[kWebUrlMax + 1];
  if (info_cfg.web_url[0]) {
    snprintf(url, sizeof(url), "%s", info_cfg.web_url);
  } else if (st.wifi_connected) {
    snprintf(url, sizeof(url), "http://%s/", st.ip[0] ? st.ip : "0.0.0.0");
  } else {
    snprintf(url, sizeof(url), "http://%s/", st.ip[0] ? st.ip : "192.168.4.1");
  }
  drawRow(268, "WebUI", url, full_right);
  drawQr(qr_x, qr_y, qr_scale, url);

  g_display.setFont();
  const char *qr_label = "WebUI QR";
  int16_t x1 = 0;
  int16_t y1 = 0;
  uint16_t tw = 0;
  uint16_t th = 0;
  g_display.getTextBounds(qr_label, 0, 0, &x1, &y1, &tw, &th);
  const int16_t qr_dim = 29 * qr_scale;
  int16_t label_x = qr_x + (qr_dim - (int16_t)tw) / 2;
  if (label_x < qr_x - 2) {
    label_x = qr_x - 2;
  }
  g_display.setCursor(label_x, 132);
  g_display.print(qr_label);
}

static void renderWifiReset() {
  g_display.fillScreen(GxEPD_WHITE);
  g_display.setTextColor(GxEPD_BLACK);
  g_display.setFont(&FreeSansBold12pt7b);
  g_display.setCursor(16, 80);
  g_display.print("Wi-Fi cleared");
  g_display.setFont(&FreeSansBold9pt7b);
  g_display.setCursor(16, 120);
  g_display.print("Join AP: AirQuality-Station");
  g_display.setCursor(16, 148);
  g_display.print("Open the captive portal to");
  g_display.setCursor(16, 172);
  g_display.print("set up Wi-Fi again.");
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
      case DisplayPage::WifiReset:
        renderWifiReset();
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
