#include "settings.h"

#include <Preferences.h>
#include <math.h>
#include <string.h>

static Preferences g_prefs;
static Settings g_settings;
static SemaphoreHandle_t g_mutex = nullptr;

static void clampSettings(Settings &s) {
  if (isnan(s.temp_offset_c) || s.temp_offset_c < kMinTempOffsetC) {
    s.temp_offset_c = kMinTempOffsetC;
  }
  if (s.temp_offset_c > kMaxTempOffsetC) {
    s.temp_offset_c = kMaxTempOffsetC;
  }
  if (s.full_refresh_every < kMinFullRefreshEvery) {
    s.full_refresh_every = kDefaultFullRefreshEvery;
  }
  if (s.full_refresh_every > kMaxFullRefreshEvery) {
    s.full_refresh_every = kMaxFullRefreshEvery;
  }
  if (s.mqtt_port == 0) {
    s.mqtt_port = kDefaultMqttPort;
  }
}

static void loadDefaults(Settings &s) {
  memset(&s, 0, sizeof(s));
  s.mqtt_enabled = false;
  s.mqtt_port = kDefaultMqttPort;
  s.webhook_enabled = false;
  s.temp_offset_c = kDefaultTempOffsetC;
  s.full_refresh_every = kDefaultFullRefreshEvery;
}

void settingsInit() {
  g_mutex = xSemaphoreCreateMutex();
  loadDefaults(g_settings);
  g_prefs.begin(kNvsNamespace, false);

  g_prefs.getString("wifi_ssid", g_settings.wifi_ssid, sizeof(g_settings.wifi_ssid));
  g_prefs.getString("wifi_pass", g_settings.wifi_password, sizeof(g_settings.wifi_password));
  g_settings.mqtt_enabled = g_prefs.getBool("mqtt_en", false);
  g_prefs.getString("mqtt_host", g_settings.mqtt_host, sizeof(g_settings.mqtt_host));
  g_settings.mqtt_port = g_prefs.getUShort("mqtt_port", kDefaultMqttPort);
  g_prefs.getString("mqtt_user", g_settings.mqtt_user, sizeof(g_settings.mqtt_user));
  g_prefs.getString("mqtt_pass", g_settings.mqtt_password, sizeof(g_settings.mqtt_password));
  g_settings.webhook_enabled = g_prefs.getBool("wh_en", false);
  g_prefs.getString("wh_url", g_settings.webhook_url, sizeof(g_settings.webhook_url));
  g_settings.temp_offset_c = g_prefs.getFloat("temp_off", kDefaultTempOffsetC);
  g_settings.full_refresh_every = g_prefs.getUChar("full_every", kDefaultFullRefreshEvery);
  clampSettings(g_settings);
}

Settings settingsGet() {
  xSemaphoreTake(g_mutex, portMAX_DELAY);
  Settings copy = g_settings;
  xSemaphoreGive(g_mutex);
  return copy;
}

void settingsSave(const Settings &in) {
  Settings s = in;
  clampSettings(s);
  xSemaphoreTake(g_mutex, portMAX_DELAY);
  g_settings = s;
  xSemaphoreGive(g_mutex);

  g_prefs.putString("wifi_ssid", s.wifi_ssid);
  g_prefs.putString("wifi_pass", s.wifi_password);
  g_prefs.putBool("mqtt_en", s.mqtt_enabled);
  g_prefs.putString("mqtt_host", s.mqtt_host);
  g_prefs.putUShort("mqtt_port", s.mqtt_port);
  g_prefs.putString("mqtt_user", s.mqtt_user);
  g_prefs.putString("mqtt_pass", s.mqtt_password);
  g_prefs.putBool("wh_en", s.webhook_enabled);
  g_prefs.putString("wh_url", s.webhook_url);
  g_prefs.putFloat("temp_off", s.temp_offset_c);
  g_prefs.putUChar("full_every", s.full_refresh_every);
}

bool settingsHasWifi() {
  Settings s = settingsGet();
  return s.wifi_ssid[0] != '\0';
}

void settingsSetTempOffset(float offset) {
  Settings s = settingsGet();
  s.temp_offset_c = offset;
  settingsSave(s);
}

void settingsSetFullRefreshEvery(uint8_t every) {
  Settings s = settingsGet();
  s.full_refresh_every = every;
  settingsSave(s);
}

float settingsTempOffset() { return settingsGet().temp_offset_c; }

uint8_t settingsFullRefreshEvery() { return settingsGet().full_refresh_every; }
