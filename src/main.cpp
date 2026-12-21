#include <Arduino.h>
#include <esp_task_wdt.h>

#include "app_state.h"
#include "config.h"
#include "epaper.h"
#include "history.h"
#include "mqtt_ha.h"
#include "sen55.h"
#include "settings.h"
#include "web_ui.h"
#include "webhook.h"
#include "wifi_portal.h"

static uint32_t g_last_sensor = 0;
static uint32_t g_last_history = 0;
static uint32_t g_last_flush = 0;
static uint32_t g_last_display = 0;
static uint32_t g_info_until = 0;
static bool g_touch_armed = true;
static uint32_t g_touch_high_since = 0;

static void setupWatchdog() {
  esp_task_wdt_config_t cfg = {
      .timeout_ms = kWatchdogTimeoutMs,
      .idle_core_mask = (1 << 0),
      .trigger_panic = true,
  };
  if (esp_task_wdt_reconfigure(&cfg) != ESP_OK) {
    esp_task_wdt_init(&cfg);
  }
  enableLoopWDT();
  esp_task_wdt_add(NULL);
}

static bool touchPressedEvent() {
  bool high = digitalRead(kPinTouch) == (kTouchActiveHigh ? HIGH : LOW);
  uint32_t now = millis();
  if (high) {
    if (g_touch_high_since == 0) {
      g_touch_high_since = now;
    }
    if (g_touch_armed && (now - g_touch_high_since) >= kTouchDebounceMs) {
      g_touch_armed = false;
      return true;
    }
  } else {
    g_touch_high_since = 0;
    g_touch_armed = true;
  }
  return false;
}

static void showInfoPage() {
  AppState st = appStateSnapshot();
  if (st.ota_in_progress || st.info_page_active) {
    return;
  }
  appStateSetInfoPage(true);
  appStateSetPage(DisplayPage::DeviceInfo);
  epaperRequest(DisplayPage::DeviceInfo, true);
  g_info_until = millis() + kInfoPageDurationMs;
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.printf("\n%s %s\n", kFirmwareName, kFirmwareVersion);

  pinMode(kPinTouch, INPUT);
  appStateInit();
  settingsInit();
  setupWatchdog();

  historyBegin();
  sen55Begin();

  if (!epaperBegin()) {
    Serial.println("E-Paper init failed");
  } else {
    epaperStartTask();
  }

  wifiBegin();
  webBegin();
  mqttBegin();

  g_last_flush = millis();
  g_last_display = 0;
}

void loop() {
  esp_task_wdt_reset();

  wifiLoop();
  webLoop();
  mqttLoop();
  webhookLoop();

  uint32_t now = millis();

  if (now - g_last_sensor >= kSensorIntervalMs) {
    g_last_sensor = now;
    SensorReadings r{};
    if (sen55Read(r, settingsTempOffset())) {
      appStateSetReadings(r);
    }
  }

  if (now - g_last_history >= kHistorySampleMs) {
    g_last_history = now;
    AppState st = appStateSnapshot();
    if (st.readings.valid) {
      historyAdd(st.readings, wifiUnixTime());
    }
  }

  if (now - g_last_flush >= kHistoryFlushMs) {
    g_last_flush = now;
    historyFlush();
  }

  AppState st = appStateSnapshot();
  if (st.info_page_active && now >= g_info_until) {
    appStateSetInfoPage(false);
    appStateSetPage(DisplayPage::Dashboard);
    epaperRequest(DisplayPage::Dashboard, false);
    g_last_display = now;
  }

  if (touchPressedEvent()) {
    showInfoPage();
  }

  if (!st.ota_in_progress && !st.info_page_active && (now - g_last_display >= kDisplayIntervalMs)) {
    g_last_display = now;
    appStateSetPage(DisplayPage::Dashboard);
    epaperRequest(DisplayPage::Dashboard, false);
  }

  delay(5);
}
