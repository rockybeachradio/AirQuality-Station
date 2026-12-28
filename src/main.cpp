#include <Arduino.h>
#include <esp_task_wdt.h>

#include "alerts.h"
#include "app_state.h"
#include "config.h"
#include "epaper.h"
#include "history.h"
#include "mqtt_ha.h"
#include "ota_updater.h"
#include "sen55.h"
#include "settings.h"
#include "sys_info.h"
#include "touch_input.h"
#include "web_ui.h"
#include "webhook.h"
#include "wifi_portal.h"

static uint32_t g_last_sensor = 0;
static uint32_t g_last_history = 0;
static uint32_t g_last_flush = 0;
static uint32_t g_last_display = 0;
static uint32_t g_boot_done_ms = 0;
static bool g_initial_dashboard_drawn = false;
static bool g_first_sensor = true;
static uint32_t g_info_until = 0;
static uint32_t g_touch_high_since = 0;
static bool g_touch_long_fired = false;
static bool g_touch_armed = false;
static uint32_t g_touch_idle_since = 0;
static volatile uint32_t g_touch_press_count = 0;
static volatile uint32_t g_touch_last_press_ms = 0;
static volatile bool g_touch_digital_request = false;

int touchRawLevel() { return digitalRead(kPinTouch) == HIGH ? 1 : 0; }

uint32_t touchPressCount() { return g_touch_press_count; }

uint32_t touchLastPressMs() { return g_touch_last_press_ms; }

void touchLatchPress() {
  g_touch_press_count = g_touch_press_count + 1;
  g_touch_last_press_ms = millis();
}

bool touchIsPressed() {
  const int raw = digitalRead(kPinTouch);
  return raw == (kTouchActiveHigh ? HIGH : LOW);
}

bool touchIsArmed() { return g_touch_armed; }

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

enum class TouchEvent : uint8_t { None, ShortPress, LongPress };

static TouchEvent touchEvent() {
  AppState st = appStateSnapshot();
  if (st.ota_in_progress) {
    g_touch_high_since = 0;
    g_touch_long_fired = false;
    return TouchEvent::None;
  }

  const bool active = digitalRead(kPinTouch) == (kTouchActiveHigh ? HIGH : LOW);
  const uint32_t now = millis();

  // After boot or OTA restart GPIO3 can float or sit HIGH while the pad
  // recalibrates. Ignore every active sample until the pin has been idle.
  if (!g_touch_armed) {
    if (!active) {
      if (g_touch_idle_since == 0) {
        g_touch_idle_since = now;
      }
      if ((now - g_touch_idle_since) >= kTouchArmMs) {
        g_touch_armed = true;
        Serial.println("Touch input armed");
      }
    } else {
      g_touch_idle_since = 0;
    }
    g_touch_high_since = 0;
    g_touch_long_fired = false;
    return TouchEvent::None;
  }

  if (active) {
    if (g_touch_high_since == 0) {
      g_touch_high_since = now;
      g_touch_long_fired = false;
    }
    if (!g_touch_long_fired && (now - g_touch_high_since) >= kTouchLongPressMs) {
      g_touch_long_fired = true;
      return TouchEvent::LongPress;
    }
  } else if (g_touch_high_since != 0) {
    uint32_t held = now - g_touch_high_since;
    g_touch_high_since = 0;
    if (!g_touch_long_fired && held >= kTouchDebounceMs) {
      return TouchEvent::ShortPress;
    }
    g_touch_long_fired = false;
  }
  return TouchEvent::None;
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

bool touchTriggerShortPress() {
  AppState st = appStateSnapshot();
  if (st.ota_in_progress) {
    return false;
  }
  touchLatchPress();
  g_touch_digital_request = true;
  return true;
}

static void resetWifiFromTouch() {
  AppState st = appStateSnapshot();
  if (st.ota_in_progress) {
    return;
  }
  wifiForgetAndStartAp();
  appStateSetInfoPage(true);
  appStateSetPage(DisplayPage::WifiReset);
  epaperRequest(DisplayPage::WifiReset, true);
  g_info_until = millis() + kInfoPageDurationMs;
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.printf("\n%s %s\n", kFirmwareName, kFirmwareVersion);

  pinMode(kPinTouch, kTouchActiveHigh ? INPUT_PULLDOWN : INPUT_PULLUP);
  appStateInit();
  settingsInit();
  setupWatchdog();

  historyBegin();
  sen55Begin();
  sen55ApplyFanAutoClean(settingsGet().fan_auto_clean);

  if (!epaperBegin()) {
    Serial.println("E-Paper init failed");
  } else {
    epaperStartTask();
  }

  sysInfoBegin();
  wifiBegin();
  webBegin();
  mqttBegin();
  otaUpdaterBegin();

  g_last_flush = millis();
  g_last_display = 0;
  g_boot_done_ms = millis();
}

void loop() {
  esp_task_wdt_reset();

  sysInfoLoop();
  wifiLoop();
  webLoop();
  mqttLoop();
  webhookLoop();

  uint32_t now = millis();

  if (g_first_sensor || (now - g_last_sensor >= kSensorIntervalMs)) {
    g_first_sensor = false;
    g_last_sensor = now;
    SensorReadings r{};
    if (sen55Read(r, settingsTempOffset())) {
      appStateSetReadings(r);
      alertsUpdate(r, settingsGet());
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
    g_initial_dashboard_drawn = true;
  }

  TouchEvent te = touchEvent();
  if (te == TouchEvent::ShortPress) {
    touchLatchPress();
    showInfoPage();
  } else if (te == TouchEvent::LongPress) {
    resetWifiFromTouch();
  }
  if (g_touch_digital_request) {
    g_touch_digital_request = false;
    showInfoPage();
  }

  st = appStateSnapshot();
  if (!g_initial_dashboard_drawn && !st.ota_in_progress && !st.info_page_active &&
      (st.readings.valid || (now - g_boot_done_ms) >= 5000)) {
    g_initial_dashboard_drawn = true;
    g_last_display = now;
    appStateSetPage(DisplayPage::Dashboard);
    epaperRequest(DisplayPage::Dashboard, false);
  } else if (g_initial_dashboard_drawn && !st.ota_in_progress && !st.info_page_active &&
             (now - g_last_display >= kDisplayIntervalMs)) {
    g_last_display = now;
    appStateSetPage(DisplayPage::Dashboard);
    epaperRequest(DisplayPage::Dashboard, false);
  }

  delay(5);
}
