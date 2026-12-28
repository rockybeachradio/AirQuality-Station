#include "settings.h"

#include <Preferences.h>
#include <nvs.h>
#include <math.h>
#include <string.h>

static Preferences g_prefs;
static Settings g_settings;
static SemaphoreHandle_t g_mutex = nullptr;

static float clampf(float v, float lo, float hi, float fallback) {
  if (isnan(v)) {
    return fallback;
  }
  if (v < lo) {
    return lo;
  }
  if (v > hi) {
    return hi;
  }
  return v;
}

static void clampSettings(Settings &s) {
  s.temp_offset_c = clampf(s.temp_offset_c, kMinTempOffsetC, kMaxTempOffsetC, kDefaultTempOffsetC);
  if (s.full_refresh_every < kMinFullRefreshEvery) {
    s.full_refresh_every = kDefaultFullRefreshEvery;
  }
  if (s.full_refresh_every > kMaxFullRefreshEvery) {
    s.full_refresh_every = kMaxFullRefreshEvery;
  }
  if (s.mqtt_port == 0) {
    s.mqtt_port = kDefaultMqttPort;
  }
  if (s.webhook_interval_s < kMinWebhookIntervalS) {
    s.webhook_interval_s = kDefaultWebhookIntervalS;
  }
  if (s.webhook_interval_s > kMaxWebhookIntervalS) {
    s.webhook_interval_s = kMaxWebhookIntervalS;
  }

  s.temp_min = clampf(s.temp_min, -20.0f, 60.0f, kDefaultTempMin);
  s.temp_max = clampf(s.temp_max, -20.0f, 60.0f, kDefaultTempMax);
  if (s.temp_min > s.temp_max) {
    float tmp = s.temp_min;
    s.temp_min = s.temp_max;
    s.temp_max = tmp;
  }
  s.humidity_min = clampf(s.humidity_min, 0.0f, 100.0f, kDefaultHumidityMin);
  s.humidity_max = clampf(s.humidity_max, 0.0f, 100.0f, kDefaultHumidityMax);
  if (s.humidity_min > s.humidity_max) {
    float tmp = s.humidity_min;
    s.humidity_min = s.humidity_max;
    s.humidity_max = tmp;
  }
  s.voc_max = clampf(s.voc_max, 1.0f, 500.0f, kDefaultVocMax);
  s.nox_max = clampf(s.nox_max, 1.0f, 500.0f, kDefaultNoxMax);
  s.pm1_max = clampf(s.pm1_max, 0.0f, 1000.0f, kDefaultPm1Max);
  s.pm25_max = clampf(s.pm25_max, 0.0f, 1000.0f, kDefaultPm25Max);
  s.pm4_max = clampf(s.pm4_max, 0.0f, 1000.0f, kDefaultPm4Max);
  s.pm10_max = clampf(s.pm10_max, 0.0f, 1000.0f, kDefaultPm10Max);
  s.temp_info_min = clampf(s.temp_info_min, -20.0f, 60.0f, kDefaultTempInfoMin);
  s.temp_info_max = clampf(s.temp_info_max, -20.0f, 60.0f, kDefaultTempInfoMax);
  if (s.temp_info_min > s.temp_info_max) {
    float tmp = s.temp_info_min;
    s.temp_info_min = s.temp_info_max;
    s.temp_info_max = tmp;
  }
  s.humidity_info_min = clampf(s.humidity_info_min, 0.0f, 100.0f, kDefaultHumidityInfoMin);
  s.humidity_info_max = clampf(s.humidity_info_max, 0.0f, 100.0f, kDefaultHumidityInfoMax);
  if (s.humidity_info_min > s.humidity_info_max) {
    float tmp = s.humidity_info_min;
    s.humidity_info_min = s.humidity_info_max;
    s.humidity_info_max = tmp;
  }
  s.voc_info_max = clampf(s.voc_info_max, 1.0f, 500.0f, kDefaultVocInfoMax);
  s.nox_info_max = clampf(s.nox_info_max, 1.0f, 500.0f, kDefaultNoxInfoMax);
  s.pm1_info_max = clampf(s.pm1_info_max, 0.0f, 1000.0f, kDefaultPm1InfoMax);
  s.pm25_info_max = clampf(s.pm25_info_max, 0.0f, 1000.0f, kDefaultPm25InfoMax);
  s.pm4_info_max = clampf(s.pm4_info_max, 0.0f, 1000.0f, kDefaultPm4InfoMax);
  s.pm10_info_max = clampf(s.pm10_info_max, 0.0f, 1000.0f, kDefaultPm10InfoMax);
  s.hysteresis_pct = clampf(s.hysteresis_pct, kMinHysteresisPct, kMaxHysteresisPct, kDefaultHysteresisPct);

  if (s.subnet[0] == '\0') {
    strncpy(s.subnet, "255.255.255.0", sizeof(s.subnet) - 1);
  }

  if (strcmp(s.ui_lang, "de") != 0) {
    strncpy(s.ui_lang, "en", sizeof(s.ui_lang) - 1);
    s.ui_lang[sizeof(s.ui_lang) - 1] = '\0';
  }
  if (s.temp_unit[0] != 'F') {
    s.temp_unit[0] = 'C';
  }
  s.temp_unit[1] = '\0';

  // Trim device_name and fall back to the default friendly name when empty.
  char *start = s.device_name;
  while (*start == ' ' || *start == '\t') {
    start++;
  }
  if (start != s.device_name) {
    memmove(s.device_name, start, strlen(start) + 1);
  }
  size_t n = strlen(s.device_name);
  while (n > 0 && (s.device_name[n - 1] == ' ' || s.device_name[n - 1] == '\t')) {
    s.device_name[--n] = '\0';
  }
  if (s.device_name[0] == '\0') {
    strncpy(s.device_name, kDefaultDeviceName, sizeof(s.device_name) - 1);
    s.device_name[sizeof(s.device_name) - 1] = '\0';
  }

  char *url = s.web_url;
  while (*url == ' ' || *url == '\t') {
    url++;
  }
  if (url != s.web_url) {
    memmove(s.web_url, url, strlen(url) + 1);
  }
  size_t url_n = strlen(s.web_url);
  while (url_n > 0 && (s.web_url[url_n - 1] == ' ' || s.web_url[url_n - 1] == '\t' ||
                       s.web_url[url_n - 1] == '/')) {
    s.web_url[--url_n] = '\0';
  }

  if (strcmp(s.ipv6_mode, "off") != 0 && strcmp(s.ipv6_mode, "static") != 0) {
    strncpy(s.ipv6_mode, "auto", sizeof(s.ipv6_mode) - 1);
    s.ipv6_mode[sizeof(s.ipv6_mode) - 1] = '\0';
  }
  if (s.ipv6_prefix < 1 || s.ipv6_prefix > 128) {
    s.ipv6_prefix = kDefaultIpv6Prefix;
  }
}

static void loadDefaults(Settings &s) {
  memset(&s, 0, sizeof(s));
  s.mqtt_enabled = false;
  s.mqtt_port = kDefaultMqttPort;
  s.webhook_enabled = false;
  s.webhook_interval_s = kDefaultWebhookIntervalS;
  s.temp_offset_c = kDefaultTempOffsetC;
  s.full_refresh_every = kDefaultFullRefreshEvery;
  s.temp_min = kDefaultTempMin;
  s.temp_max = kDefaultTempMax;
  s.humidity_min = kDefaultHumidityMin;
  s.humidity_max = kDefaultHumidityMax;
  s.voc_max = kDefaultVocMax;
  s.nox_max = kDefaultNoxMax;
  s.pm1_max = kDefaultPm1Max;
  s.pm25_max = kDefaultPm25Max;
  s.pm4_max = kDefaultPm4Max;
  s.pm10_max = kDefaultPm10Max;
  s.temp_info_min = kDefaultTempInfoMin;
  s.temp_info_max = kDefaultTempInfoMax;
  s.humidity_info_min = kDefaultHumidityInfoMin;
  s.humidity_info_max = kDefaultHumidityInfoMax;
  s.voc_info_max = kDefaultVocInfoMax;
  s.nox_info_max = kDefaultNoxInfoMax;
  s.pm1_info_max = kDefaultPm1InfoMax;
  s.pm25_info_max = kDefaultPm25InfoMax;
  s.pm4_info_max = kDefaultPm4InfoMax;
  s.pm10_info_max = kDefaultPm10InfoMax;
  s.hysteresis_pct = kDefaultHysteresisPct;
  s.fan_auto_clean = true;
  s.use_dhcp = true;
  strncpy(s.subnet, "255.255.255.0", sizeof(s.subnet) - 1);
  strncpy(s.ui_lang, "en", sizeof(s.ui_lang) - 1);
  strncpy(s.temp_unit, "C", sizeof(s.temp_unit) - 1);
  strncpy(s.device_name, kDefaultDeviceName, sizeof(s.device_name) - 1);
  strncpy(s.ipv6_mode, "auto", sizeof(s.ipv6_mode) - 1);
  s.ipv6_prefix = kDefaultIpv6Prefix;
}

static void nvsLogSpace() {
  nvs_stats_t stats{};
  if (nvs_get_stats(kNvsNamespace, &stats) == ESP_OK) {
    Serial.printf("NVS '%s': used=%u free=%u total=%u namespaces=%u\n", kNvsNamespace,
                  (unsigned)stats.used_entries, (unsigned)stats.free_entries,
                  (unsigned)stats.total_entries, (unsigned)stats.namespace_count);
  } else if (nvs_get_stats(nullptr, &stats) == ESP_OK) {
    Serial.printf("NVS: used=%u free=%u total=%u\n", (unsigned)stats.used_entries,
                  (unsigned)stats.free_entries, (unsigned)stats.total_entries);
  }
}

static void putStr(const char *key, const char *val) {
  size_t n = g_prefs.putString(key, val ? val : "");
  if (val && val[0] && n == 0) {
    Serial.printf("NVS write failed for key '%s'\n", key);
  }
}

void settingsInit() {
  g_mutex = xSemaphoreCreateMutex();
  loadDefaults(g_settings);
  if (!g_prefs.begin(kNvsNamespace, false)) {
    Serial.println("NVS settings namespace open failed");
  } else {
    nvsLogSpace();
  }

  g_prefs.getString("wifi_ssid", g_settings.wifi_ssid, sizeof(g_settings.wifi_ssid));
  g_prefs.getString("wifi_pass", g_settings.wifi_password, sizeof(g_settings.wifi_password));
  g_settings.mqtt_enabled = g_prefs.getBool("mqtt_en", false);
  g_prefs.getString("mqtt_host", g_settings.mqtt_host, sizeof(g_settings.mqtt_host));
  g_settings.mqtt_port = g_prefs.getUShort("mqtt_port", kDefaultMqttPort);
  g_prefs.getString("mqtt_user", g_settings.mqtt_user, sizeof(g_settings.mqtt_user));
  g_prefs.getString("mqtt_pass", g_settings.mqtt_password, sizeof(g_settings.mqtt_password));
  g_settings.webhook_enabled = g_prefs.getBool("wh_en", false);
  g_prefs.getString("wh_url", g_settings.webhook_url, sizeof(g_settings.webhook_url));
  g_settings.webhook_interval_s = g_prefs.getUShort("wh_int", kDefaultWebhookIntervalS);
  g_settings.temp_offset_c = g_prefs.getFloat("temp_off", kDefaultTempOffsetC);
  g_settings.full_refresh_every = g_prefs.getUChar("full_every", kDefaultFullRefreshEvery);

  g_settings.temp_min = g_prefs.getFloat("temp_min", kDefaultTempMin);
  g_settings.temp_max = g_prefs.getFloat("temp_max", kDefaultTempMax);
  g_settings.humidity_min = g_prefs.getFloat("hum_min", kDefaultHumidityMin);
  g_settings.humidity_max = g_prefs.getFloat("hum_max", kDefaultHumidityMax);
  g_settings.voc_max = g_prefs.getFloat("voc_max", kDefaultVocMax);
  g_settings.nox_max = g_prefs.getFloat("nox_max", kDefaultNoxMax);
  g_settings.pm1_max = g_prefs.getFloat("pm1_max", kDefaultPm1Max);
  g_settings.pm25_max = g_prefs.getFloat("pm25_max", kDefaultPm25Max);
  g_settings.pm4_max = g_prefs.getFloat("pm4_max", kDefaultPm4Max);
  g_settings.pm10_max = g_prefs.getFloat("pm10_max", kDefaultPm10Max);
  g_settings.temp_info_min = g_prefs.getFloat("t_inf_min", kDefaultTempInfoMin);
  g_settings.temp_info_max = g_prefs.getFloat("t_inf_max", kDefaultTempInfoMax);
  g_settings.humidity_info_min = g_prefs.getFloat("h_inf_min", kDefaultHumidityInfoMin);
  g_settings.humidity_info_max = g_prefs.getFloat("h_inf_max", kDefaultHumidityInfoMax);
  g_settings.voc_info_max = g_prefs.getFloat("voc_inf_max", kDefaultVocInfoMax);
  g_settings.nox_info_max = g_prefs.getFloat("nox_inf_max", kDefaultNoxInfoMax);
  g_settings.pm1_info_max = g_prefs.getFloat("pm1_inf_max", kDefaultPm1InfoMax);
  g_settings.pm25_info_max = g_prefs.getFloat("pm25_inf_max", kDefaultPm25InfoMax);
  g_settings.pm4_info_max = g_prefs.getFloat("pm4_inf_max", kDefaultPm4InfoMax);
  g_settings.pm10_info_max = g_prefs.getFloat("pm10_inf_max", kDefaultPm10InfoMax);
  g_settings.hysteresis_pct = g_prefs.getFloat("hyst_pct", kDefaultHysteresisPct);
  g_settings.fan_auto_clean = g_prefs.getBool("fan_auto_clean", true);

  g_settings.use_dhcp = g_prefs.getBool("use_dhcp", true);
  g_prefs.getString("static_ip", g_settings.static_ip, sizeof(g_settings.static_ip));
  g_prefs.getString("gateway", g_settings.gateway, sizeof(g_settings.gateway));
  if (g_prefs.isKey("subnet")) {
    g_prefs.getString("subnet", g_settings.subnet, sizeof(g_settings.subnet));
  }
  g_prefs.getString("dns", g_settings.dns, sizeof(g_settings.dns));
  g_prefs.getString("web_user", g_settings.web_user, sizeof(g_settings.web_user));
  g_prefs.getString("web_pass", g_settings.web_password, sizeof(g_settings.web_password));
  if (g_prefs.isKey("ui_lang")) {
    g_prefs.getString("ui_lang", g_settings.ui_lang, sizeof(g_settings.ui_lang));
  }
  if (g_prefs.isKey("temp_unit")) {
    g_prefs.getString("temp_unit", g_settings.temp_unit, sizeof(g_settings.temp_unit));
  }
  if (g_prefs.isKey("dev_name")) {
    g_prefs.getString("dev_name", g_settings.device_name, sizeof(g_settings.device_name));
  }
  if (g_prefs.isKey("web_url")) {
    g_prefs.getString("web_url", g_settings.web_url, sizeof(g_settings.web_url));
  }
  if (g_prefs.isKey("ipv6_mode")) {
    g_prefs.getString("ipv6_mode", g_settings.ipv6_mode, sizeof(g_settings.ipv6_mode));
  }
  if (g_prefs.isKey("ipv6_addr")) {
    g_prefs.getString("ipv6_addr", g_settings.ipv6_addr, sizeof(g_settings.ipv6_addr));
  }
  g_settings.ipv6_prefix = g_prefs.getUChar("ipv6_prefix", kDefaultIpv6Prefix);
  if (g_prefs.isKey("ipv6_gw")) {
    g_prefs.getString("ipv6_gw", g_settings.ipv6_gw, sizeof(g_settings.ipv6_gw));
  }
  if (g_prefs.isKey("ipv6_dns")) {
    g_prefs.getString("ipv6_dns", g_settings.ipv6_dns, sizeof(g_settings.ipv6_dns));
  }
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

  putStr("wifi_ssid", s.wifi_ssid);
  putStr("wifi_pass", s.wifi_password);
  g_prefs.putBool("mqtt_en", s.mqtt_enabled);
  putStr("mqtt_host", s.mqtt_host);
  g_prefs.putUShort("mqtt_port", s.mqtt_port);
  putStr("mqtt_user", s.mqtt_user);
  putStr("mqtt_pass", s.mqtt_password);
  g_prefs.putBool("wh_en", s.webhook_enabled);
  putStr("wh_url", s.webhook_url);
  g_prefs.putUShort("wh_int", s.webhook_interval_s);
  g_prefs.putFloat("temp_off", s.temp_offset_c);
  g_prefs.putUChar("full_every", s.full_refresh_every);
  g_prefs.putFloat("temp_min", s.temp_min);
  g_prefs.putFloat("temp_max", s.temp_max);
  g_prefs.putFloat("hum_min", s.humidity_min);
  g_prefs.putFloat("hum_max", s.humidity_max);
  g_prefs.putFloat("voc_max", s.voc_max);
  g_prefs.putFloat("nox_max", s.nox_max);
  g_prefs.putFloat("pm1_max", s.pm1_max);
  g_prefs.putFloat("pm25_max", s.pm25_max);
  g_prefs.putFloat("pm4_max", s.pm4_max);
  g_prefs.putFloat("pm10_max", s.pm10_max);
  g_prefs.putFloat("t_inf_min", s.temp_info_min);
  g_prefs.putFloat("t_inf_max", s.temp_info_max);
  g_prefs.putFloat("h_inf_min", s.humidity_info_min);
  g_prefs.putFloat("h_inf_max", s.humidity_info_max);
  g_prefs.putFloat("voc_inf_max", s.voc_info_max);
  g_prefs.putFloat("nox_inf_max", s.nox_info_max);
  g_prefs.putFloat("pm1_inf_max", s.pm1_info_max);
  g_prefs.putFloat("pm25_inf_max", s.pm25_info_max);
  g_prefs.putFloat("pm4_inf_max", s.pm4_info_max);
  g_prefs.putFloat("pm10_inf_max", s.pm10_info_max);
  g_prefs.putFloat("hyst_pct", s.hysteresis_pct);
  g_prefs.putBool("fan_auto_clean", s.fan_auto_clean);
  g_prefs.putBool("use_dhcp", s.use_dhcp);
  putStr("static_ip", s.static_ip);
  putStr("gateway", s.gateway);
  putStr("subnet", s.subnet);
  putStr("dns", s.dns);
  putStr("web_user", s.web_user);
  putStr("web_pass", s.web_password);
  putStr("ui_lang", s.ui_lang);
  putStr("temp_unit", s.temp_unit);
  putStr("dev_name", s.device_name);
  putStr("web_url", s.web_url);
  putStr("ipv6_mode", s.ipv6_mode);
  putStr("ipv6_addr", s.ipv6_addr);
  g_prefs.putUChar("ipv6_prefix", s.ipv6_prefix);
  putStr("ipv6_gw", s.ipv6_gw);
  putStr("ipv6_dns", s.ipv6_dns);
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

bool settingsWebAuthEnabled() {
  Settings s = settingsGet();
  return s.web_password[0] != '\0';
}

void settingsClearWifi() {
  Settings s = settingsGet();
  s.wifi_ssid[0] = '\0';
  s.wifi_password[0] = '\0';
  settingsSave(s);
}

void settingsResetAll() {
  xSemaphoreTake(g_mutex, portMAX_DELAY);
  g_prefs.clear();
  loadDefaults(g_settings);
  Settings copy = g_settings;
  xSemaphoreGive(g_mutex);
  settingsSave(copy);
  Serial.println("NVS settings namespace cleared and defaults restored");
}

void settingsMdnsHostname(char *buf, size_t len) {
  if (!buf || len == 0) {
    return;
  }
  Settings s = settingsGet();
  size_t used = 0;
  bool pending_hyphen = false;
  for (const unsigned char *p = (const unsigned char *)s.device_name; *p && used + 1 < len; p++) {
    char c = (char)*p;
    if (c >= 'A' && c <= 'Z') {
      c = (char)(c - 'A' + 'a');
    }
    const bool alnum = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
    if (alnum) {
      if (pending_hyphen && used > 0 && used + 1 < len) {
        buf[used++] = '-';
      }
      pending_hyphen = false;
      if (used + 1 < len) {
        buf[used++] = c;
      }
    } else if (c == ' ' || c == '-' || c == '_' || c == '.') {
      pending_hyphen = used > 0;
    }
  }
  buf[used] = '\0';
  if (used == 0) {
    strncpy(buf, kMdnsName, len - 1);
    buf[len - 1] = '\0';
  }
}
