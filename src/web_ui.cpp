#include "web_ui.h"

#include <ArduinoJson.h>
#include <Update.h>
#include <WebServer.h>
#include <WiFi.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "alerts.h"
#include "app_state.h"
#include "climate.h"
#include "config.h"
#include "epaper.h"
#include "history.h"
#include "mqtt_ha.h"
#include "net_util.h"
#include "ota_updater.h"
#include "sen55.h"
#include "settings.h"
#include "sys_info.h"
#include "touch_input.h"
#include "web_page.h"
#include "webhook.h"
#include "wifi_portal.h"

static WebServer g_server(kHttpPort);
static uint32_t g_reboot_at = 0;

static void sendJson(int code, const char *json) {
  g_server.send(code, "application/json", json);
}

static bool requireAuth() {
  Settings s = settingsGet();
  if (s.web_password[0] == '\0') {
    return true;
  }
  const char *user = s.web_user[0] ? s.web_user : "admin";
  if (g_server.authenticate(user, s.web_password)) {
    return true;
  }
  const char *realm = s.device_name[0] ? s.device_name : kDefaultDeviceName;
  g_server.requestAuthentication(BASIC_AUTH, realm, "Authentication required");
  return false;
}

static size_t jsonEscape(char *dst, size_t dst_len, const char *src) {
  size_t used = 0;
  if (!dst || dst_len == 0) {
    return 0;
  }
  dst[0] = '\0';
  if (!src) {
    return 0;
  }
  for (const unsigned char *p = (const unsigned char *)src; *p && used + 2 < dst_len; p++) {
    if (*p == '"' || *p == '\\') {
      if (used + 3 >= dst_len) {
        break;
      }
      dst[used++] = '\\';
      dst[used++] = (char)*p;
    } else if (*p < 0x20) {
      continue;
    } else {
      dst[used++] = (char)*p;
    }
  }
  dst[used] = '\0';
  return used;
}

static void sendNoStore() {
  g_server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
  g_server.sendHeader("Pragma", "no-cache");
}

static void jsonNumOrNull(char *dst, size_t len, bool valid, float value) {
  if (!valid || isnan(value)) {
    snprintf(dst, len, "null");
    return;
  }
  snprintf(dst, len, "%.1f", value);
}

static void jsonAlertFlags(char *dst, size_t len, const AlertFlags &flags) {
  snprintf(dst, len,
           "{\"any\":%s,\"temp\":%s,\"humidity\":%s,\"voc\":%s,\"nox\":%s,"
           "\"pm1\":%s,\"pm25\":%s,\"pm4\":%s,\"pm10\":%s}",
           flags.any ? "true" : "false", flags.temp ? "true" : "false",
           flags.humidity ? "true" : "false", flags.voc ? "true" : "false",
           flags.nox ? "true" : "false", flags.pm1 ? "true" : "false",
           flags.pm25 ? "true" : "false", flags.pm4 ? "true" : "false",
           flags.pm10 ? "true" : "false");
}

static void handleRoot() {
  if (!requireAuth()) {
    return;
  }
  const bool want_full = g_server.hasArg("full") && g_server.arg("full") == "1";
  if (wifiIsApMode() && !want_full) {
    sendNoStore();
    g_server.send_P(200, "text/html", PORTAL_HTML);
    return;
  }
  if (wifiIsApMode()) {
    sendNoStore();
  }
  g_server.send_P(200, "text/html", INDEX_HTML);
}

static void handleCaptive() {
  sendNoStore();
  g_server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
  g_server.send(302, "text/plain", "");
}

static void handleStatus() {
  AppState st = appStateSnapshot();
  Settings cfg = settingsGet();
  char ssid[kSsidMax * 2 + 1];
  char ip[40];
  char mac[40];
  jsonEscape(ssid, sizeof(ssid), st.ssid);
  jsonEscape(ip, sizeof(ip), st.ip);
  jsonEscape(mac, sizeof(mac), st.mac);
  OtaStatus ota = otaStatusSnapshot();
  AlertFlags alerts = alertsSnapshot();
  AlertFlags info_alerts = infoAlertsSnapshot();
  static char latest[48];
  static char dl[520];
  static char ota_err[360];
  jsonEscape(latest, sizeof(latest), ota.latest_version);
  jsonEscape(dl, sizeof(dl), ota.download_url);
  jsonEscape(ota_err, sizeof(ota_err), ota.error);
  char ui_lang[8];
  char temp_unit[4];
  char device_name[kDeviceNameMax * 2 + 1];
  jsonEscape(ui_lang, sizeof(ui_lang), cfg.ui_lang);
  jsonEscape(temp_unit, sizeof(temp_unit), cfg.temp_unit);
  jsonEscape(device_name, sizeof(device_name), cfg.device_name);
  char web_url[kWebUrlMax * 2 + 1];
  jsonEscape(web_url, sizeof(web_url), cfg.web_url);
  char ipv6_mode[16];
  jsonEscape(ipv6_mode, sizeof(ipv6_mode), cfg.ipv6_mode);
  static char ipv6_json[768];
  wifiIpv6Json(ipv6_json, sizeof(ipv6_json));
  SysInfo sys = sysInfoSnapshot();
  char last_check[48];
  jsonEscape(last_check, sizeof(last_check), ota.last_check);
  char dew_point[16];
  char abs_humidity[16];
  jsonNumOrNull(dew_point, sizeof(dew_point), st.readings.valid,
                climateDewPointC(st.readings.temperature, st.readings.humidity));
  jsonNumOrNull(abs_humidity, sizeof(abs_humidity), st.readings.valid,
                climateAbsHumidity(st.readings.temperature, st.readings.humidity));
  static char alerts_json[192];
  static char info_alerts_json[192];
  jsonAlertFlags(alerts_json, sizeof(alerts_json), alerts);
  jsonAlertFlags(info_alerts_json, sizeof(info_alerts_json), info_alerts);
  static char json[kJsonStatusBytes];
  snprintf(json, sizeof(json),
           "{\"device\":\"%s\",\"firmware\":\"%s\",\"valid\":%s,"
           "\"pm1\":%.1f,\"pm25\":%.1f,\"pm4\":%.1f,\"pm10\":%.1f,"
           "\"humidity\":%.1f,\"temperature\":%.1f,\"voc\":%.0f,\"nox\":%.0f,"
           "\"dew_point\":%s,\"abs_humidity\":%s,"
           "\"temp_offset\":%.1f,\"full_refresh_every\":%u,"
           "\"rssi\":%d,\"uptime\":%lu,\"wifi\":%s,\"mqtt\":%s,\"ap\":%s,"
           "\"mqtt_enabled\":%s,\"webhook_enabled\":%s,\"webhook_error\":%s,"
           "\"ip\":\"%s\",\"ssid\":\"%s\",\"mac\":\"%s\",\"history\":%u,"
           "\"ui_lang\":\"%s\",\"temp_unit\":\"%s\",\"device_name\":\"%s\","
           "\"web_url\":\"%s\",\"display_interval_s\":%u,\"ipv6_mode\":\"%s\",\"ipv6\":%s,"
           "\"temp_min\":%.1f,\"temp_max\":%.1f,\"humidity_min\":%.1f,\"humidity_max\":%.1f,"
           "\"voc_max\":%.1f,\"nox_max\":%.1f,\"pm1_max\":%.1f,\"pm25_max\":%.1f,"
           "\"pm4_max\":%.1f,\"pm10_max\":%.1f,"
           "\"alerts\":%s,\"info_alerts\":%s,\"overall_status\":\"%s\","
           "\"thresholds\":{\"temp_min\":%.1f,\"temp_max\":%.1f,\"humidity_min\":%.1f,"
           "\"humidity_max\":%.1f,\"voc_max\":%.1f,\"nox_max\":%.1f,\"pm1_max\":%.1f,"
           "\"pm25_max\":%.1f,\"pm4_max\":%.1f,\"pm10_max\":%.1f,"
           "\"temp_info_min\":%.1f,\"temp_info_max\":%.1f,\"humidity_info_min\":%.1f,"
           "\"humidity_info_max\":%.1f,\"voc_info_max\":%.1f,\"nox_info_max\":%.1f,"
           "\"pm1_info_max\":%.1f,\"pm25_info_max\":%.1f,\"pm4_info_max\":%.1f,"
           "\"pm10_info_max\":%.1f,\"hysteresis_pct\":%.1f},"
           "\"ota\":{\"current_version\":\"%s\",\"latest_version\":\"%s\",\"update_available\":%s,"
           "\"checking\":%s,\"updating\":%s,\"progress\":%u,\"error\":\"%s\",\"message\":\"%s\","
           "\"download_url\":\"%s\",\"last_check\":\"%s\",\"last_check_unix\":%lu},"
           "\"system\":{\"cpu_pct\":%.1f,\"cpu_peak_pct\":%.1f,\"heap_pct\":%.1f,\"heap_peak_pct\":%.1f,"
           "\"heap_used_kb\":%u,\"heap_total_kb\":%u,\"heap_free_kb\":%u,\"heap_min_free_kb\":%u,"
           "\"app_pct\":%.1f,\"app_used_mb\":%.2f,\"app_total_mb\":%.2f,"
           "\"fs_pct\":%.1f,\"fs_used_kb\":%.0f,\"fs_total_kb\":%.0f}}",
           kHostname, kFirmwareVersion, st.readings.valid ? "true" : "false", st.readings.pm1,
           st.readings.pm25, st.readings.pm4, st.readings.pm10, st.readings.humidity,
           st.readings.temperature, st.readings.voc, st.readings.nox, dew_point, abs_humidity,
           cfg.temp_offset_c, (unsigned)cfg.full_refresh_every, (int)st.rssi,
           (unsigned long)((millis() - st.boot_ms) / 1000), st.wifi_connected ? "true" : "false",
           st.mqtt_connected ? "true" : "false", wifiIsApMode() ? "true" : "false",
           cfg.mqtt_enabled ? "true" : "false", cfg.webhook_enabled ? "true" : "false",
           webhookHasError() ? "true" : "false", ip, ssid, mac,
           (unsigned)historyCount(), ui_lang, temp_unit, device_name, web_url,
           (unsigned)(kDisplayIntervalMs / 1000), ipv6_mode, ipv6_json, cfg.temp_min, cfg.temp_max, cfg.humidity_min,
           cfg.humidity_max, cfg.voc_max, cfg.nox_max, cfg.pm1_max, cfg.pm25_max, cfg.pm4_max,
           cfg.pm10_max, alerts_json, info_alerts_json, alertsOverallStatus(), cfg.temp_min,
           cfg.temp_max, cfg.humidity_min, cfg.humidity_max, cfg.voc_max, cfg.nox_max, cfg.pm1_max,
           cfg.pm25_max, cfg.pm4_max, cfg.pm10_max, cfg.temp_info_min, cfg.temp_info_max,
           cfg.humidity_info_min, cfg.humidity_info_max, cfg.voc_info_max, cfg.nox_info_max,
           cfg.pm1_info_max, cfg.pm25_info_max, cfg.pm4_info_max, cfg.pm10_info_max,
           cfg.hysteresis_pct, ota.current_version, latest, ota.update_available ? "true" : "false",
           ota.checking ? "true" : "false", ota.updating ? "true" : "false", (unsigned)ota.progress,
           ota_err, ota_err, dl, last_check, (unsigned long)ota.last_check_unix, sys.cpu_pct,
           sys.cpu_peak_pct, sys.heap_pct, sys.heap_peak_pct, (unsigned)sys.heap_used_kb,
           (unsigned)sys.heap_total_kb, (unsigned)sys.heap_free_kb, (unsigned)sys.heap_min_free_kb,
           sys.app_pct, sys.app_used_mb, sys.app_total_mb, sys.fs_pct, sys.fs_used_kb, sys.fs_total_kb);
  sendJson(200, json);
}

static void handleHistory() {
  g_server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  g_server.send(200, "application/json", "");
  g_server.sendContent("{\"interval_s\":60,\"samples\":[");
  uint16_t n = historyCount();
  char line[160];
  for (uint16_t i = 0; i < n; i++) {
    HistorySample s{};
    if (!historyGet(i, s)) {
      break;
    }
    auto f = [](int16_t x10) -> float {
      return (x10 == INT16_MIN) ? NAN : (x10 / 10.0f);
    };
    snprintf(line, sizeof(line),
             "%s{\"ts\":%lu,\"pm1\":%.1f,\"pm25\":%.1f,\"pm4\":%.1f,\"pm10\":%.1f,"
             "\"humidity\":%.1f,\"temperature\":%.1f,\"voc\":%d,\"nox\":%d}",
             i ? "," : "", (unsigned long)s.ts, f(s.pm1_x10), f(s.pm25_x10), f(s.pm4_x10),
             f(s.pm10_x10), f(s.rh_x10), f(s.temp_x10), (int)s.voc, (int)s.nox);
    g_server.sendContent(line);
    if ((i & 31) == 0) {
      yield();
    }
  }
  g_server.sendContent("]}");
  g_server.sendContent("");
}

static void handleRefresh() {
  appStateRequestFullRefresh();
  epaperRequest(DisplayPage::Dashboard, true);
  sendJson(200, "{\"ok\":true}");
}

static void copyJsonString(JsonVariantConst v, char *dst, size_t len) {
  if (v.is<const char *>()) {
    strncpy(dst, v.as<const char *>(), len - 1);
    dst[len - 1] = '\0';
  }
}

static void handleGetSettings() {
  if (!requireAuth()) {
    return;
  }
  Settings s = settingsGet();
  JsonDocument doc;
  doc["wifi_ssid"] = s.wifi_ssid;
  doc["wifi_password_set"] = s.wifi_password[0] != '\0';
  doc["mqtt_enabled"] = s.mqtt_enabled;
  doc["mqtt_host"] = s.mqtt_host;
  doc["mqtt_port"] = s.mqtt_port;
  doc["mqtt_user"] = s.mqtt_user;
  doc["mqtt_password_set"] = s.mqtt_password[0] != '\0';
  doc["webhook_enabled"] = s.webhook_enabled;
  doc["webhook_url"] = s.webhook_url;
  doc["webhook_interval"] = s.webhook_interval_s;
  doc["temp_offset"] = s.temp_offset_c;
  doc["full_refresh_every"] = s.full_refresh_every;
  doc["temp_min"] = s.temp_min;
  doc["temp_max"] = s.temp_max;
  doc["humidity_min"] = s.humidity_min;
  doc["humidity_max"] = s.humidity_max;
  doc["voc_max"] = s.voc_max;
  doc["nox_max"] = s.nox_max;
  doc["pm1_max"] = s.pm1_max;
  doc["pm25_max"] = s.pm25_max;
  doc["pm4_max"] = s.pm4_max;
  doc["pm10_max"] = s.pm10_max;
  doc["temp_info_min"] = s.temp_info_min;
  doc["temp_info_max"] = s.temp_info_max;
  doc["humidity_info_min"] = s.humidity_info_min;
  doc["humidity_info_max"] = s.humidity_info_max;
  doc["voc_info_max"] = s.voc_info_max;
  doc["nox_info_max"] = s.nox_info_max;
  doc["pm1_info_max"] = s.pm1_info_max;
  doc["pm25_info_max"] = s.pm25_info_max;
  doc["pm4_info_max"] = s.pm4_info_max;
  doc["pm10_info_max"] = s.pm10_info_max;
  doc["hysteresis_pct"] = s.hysteresis_pct;
  doc["fan_auto_clean"] = s.fan_auto_clean;
  doc["use_dhcp"] = s.use_dhcp;
  doc["static_ip"] = s.static_ip;
  doc["gateway"] = s.gateway;
  doc["subnet"] = s.subnet;
  doc["dns"] = s.dns;
  doc["web_user"] = s.web_user;
  doc["web_password_set"] = s.web_password[0] != '\0';
  doc["ui_lang"] = s.ui_lang;
  doc["temp_unit"] = s.temp_unit;
  doc["device_name"] = s.device_name;
  doc["web_url"] = s.web_url;
  doc["ipv6_mode"] = s.ipv6_mode;
  doc["ipv6_addr"] = s.ipv6_addr;
  doc["ipv6_prefix"] = s.ipv6_prefix;
  doc["ipv6_gw"] = s.ipv6_gw;
  doc["ipv6_dns"] = s.ipv6_dns;
  doc["display_interval_s"] = kDisplayIntervalMs / 1000;
  String out;
  serializeJson(doc, out);
  g_server.send(200, "application/json", out);
}

static void handlePostSettings() {
  if (!requireAuth()) {
    return;
  }
  if (!g_server.hasArg("plain")) {
    sendJson(400, "{\"ok\":false,\"error\":\"missing body\"}");
    return;
  }
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, g_server.arg("plain"));
  if (err) {
    sendJson(400, "{\"ok\":false,\"error\":\"invalid json\"}");
    return;
  }

  Settings s = settingsGet();
  bool wifi_changed = false;
  bool net_changed = false;
  bool display_changed = false;
  bool name_changed = false;
  if (!doc["wifi_ssid"].isNull()) {
    char tmp[kSsidMax + 1];
    copyJsonString(doc["wifi_ssid"], tmp, sizeof(tmp));
    if (strncmp(tmp, s.wifi_ssid, sizeof(tmp)) != 0) {
      wifi_changed = true;
    }
    strncpy(s.wifi_ssid, tmp, sizeof(s.wifi_ssid) - 1);
  }
  if (!doc["wifi_password"].isNull()) {
    char tmp[kPassMax + 1];
    copyJsonString(doc["wifi_password"], tmp, sizeof(tmp));
    if (tmp[0] != '\0') {
      strncpy(s.wifi_password, tmp, sizeof(s.wifi_password) - 1);
      s.wifi_password[sizeof(s.wifi_password) - 1] = '\0';
      wifi_changed = true;
    }
  }
  if (!doc["mqtt_enabled"].isNull()) {
    s.mqtt_enabled = doc["mqtt_enabled"].as<bool>();
  }
  if (!doc["mqtt_host"].isNull()) {
    copyJsonString(doc["mqtt_host"], s.mqtt_host, sizeof(s.mqtt_host));
  }
  if (!doc["mqtt_port"].isNull()) {
    s.mqtt_port = doc["mqtt_port"].as<uint16_t>();
  }
  if (!doc["mqtt_user"].isNull()) {
    copyJsonString(doc["mqtt_user"], s.mqtt_user, sizeof(s.mqtt_user));
  }
  if (!doc["mqtt_password"].isNull()) {
    char tmp[kMqttPassMax + 1];
    copyJsonString(doc["mqtt_password"], tmp, sizeof(tmp));
    if (tmp[0] != '\0') {
      strncpy(s.mqtt_password, tmp, sizeof(s.mqtt_password) - 1);
      s.mqtt_password[sizeof(s.mqtt_password) - 1] = '\0';
    }
  }
  if (!doc["webhook_enabled"].isNull()) {
    s.webhook_enabled = doc["webhook_enabled"].as<bool>();
  }
  if (!doc["webhook_url"].isNull()) {
    copyJsonString(doc["webhook_url"], s.webhook_url, sizeof(s.webhook_url));
  }
  if (!doc["webhook_interval"].isNull()) {
    s.webhook_interval_s = doc["webhook_interval"].as<uint16_t>();
  }
  if (!doc["temp_offset"].isNull()) {
    s.temp_offset_c = doc["temp_offset"].as<float>();
  }
  if (!doc["full_refresh_every"].isNull()) {
    s.full_refresh_every = doc["full_refresh_every"].as<uint8_t>();
  }
  if (!doc["temp_min"].isNull()) {
    s.temp_min = doc["temp_min"].as<float>();
  }
  if (!doc["temp_max"].isNull()) {
    s.temp_max = doc["temp_max"].as<float>();
  }
  if (!doc["humidity_min"].isNull()) {
    s.humidity_min = doc["humidity_min"].as<float>();
  }
  if (!doc["humidity_max"].isNull()) {
    s.humidity_max = doc["humidity_max"].as<float>();
  }
  if (!doc["voc_max"].isNull()) {
    s.voc_max = doc["voc_max"].as<float>();
  }
  if (!doc["nox_max"].isNull()) {
    s.nox_max = doc["nox_max"].as<float>();
  }
  if (!doc["pm1_max"].isNull()) {
    s.pm1_max = doc["pm1_max"].as<float>();
  }
  if (!doc["pm25_max"].isNull()) {
    s.pm25_max = doc["pm25_max"].as<float>();
  }
  if (!doc["pm4_max"].isNull()) {
    s.pm4_max = doc["pm4_max"].as<float>();
  }
  if (!doc["pm10_max"].isNull()) {
    s.pm10_max = doc["pm10_max"].as<float>();
  }
  if (!doc["temp_info_min"].isNull()) {
    s.temp_info_min = doc["temp_info_min"].as<float>();
  }
  if (!doc["temp_info_max"].isNull()) {
    s.temp_info_max = doc["temp_info_max"].as<float>();
  }
  if (!doc["humidity_info_min"].isNull()) {
    s.humidity_info_min = doc["humidity_info_min"].as<float>();
  }
  if (!doc["humidity_info_max"].isNull()) {
    s.humidity_info_max = doc["humidity_info_max"].as<float>();
  }
  if (!doc["voc_info_max"].isNull()) {
    s.voc_info_max = doc["voc_info_max"].as<float>();
  }
  if (!doc["nox_info_max"].isNull()) {
    s.nox_info_max = doc["nox_info_max"].as<float>();
  }
  if (!doc["pm1_info_max"].isNull()) {
    s.pm1_info_max = doc["pm1_info_max"].as<float>();
  }
  if (!doc["pm25_info_max"].isNull()) {
    s.pm25_info_max = doc["pm25_info_max"].as<float>();
  }
  if (!doc["pm4_info_max"].isNull()) {
    s.pm4_info_max = doc["pm4_info_max"].as<float>();
  }
  if (!doc["pm10_info_max"].isNull()) {
    s.pm10_info_max = doc["pm10_info_max"].as<float>();
  }
  if (!doc["hysteresis_pct"].isNull()) {
    s.hysteresis_pct = doc["hysteresis_pct"].as<float>();
  }
  if (!doc["fan_auto_clean"].isNull()) {
    s.fan_auto_clean = doc["fan_auto_clean"].as<bool>();
  }
  if (!doc["use_dhcp"].isNull()) {
    bool dhcp = doc["use_dhcp"].as<bool>();
    if (dhcp != s.use_dhcp) {
      net_changed = true;
    }
    s.use_dhcp = dhcp;
  }
  if (!doc["static_ip"].isNull()) {
    copyJsonString(doc["static_ip"], s.static_ip, sizeof(s.static_ip));
    net_changed = true;
  }
  if (!doc["gateway"].isNull()) {
    copyJsonString(doc["gateway"], s.gateway, sizeof(s.gateway));
    net_changed = true;
  }
  if (!doc["subnet"].isNull()) {
    copyJsonString(doc["subnet"], s.subnet, sizeof(s.subnet));
    net_changed = true;
  }
  if (!doc["dns"].isNull()) {
    copyJsonString(doc["dns"], s.dns, sizeof(s.dns));
    net_changed = true;
  }
  if (!doc["web_user"].isNull()) {
    copyJsonString(doc["web_user"], s.web_user, sizeof(s.web_user));
  }
  if (!doc["web_password_clear"].isNull() && doc["web_password_clear"].as<bool>()) {
    s.web_password[0] = '\0';
  } else if (!doc["web_password"].isNull()) {
    char tmp[kPassMax + 1];
    copyJsonString(doc["web_password"], tmp, sizeof(tmp));
    if (tmp[0] != '\0') {
      strncpy(s.web_password, tmp, sizeof(s.web_password) - 1);
      s.web_password[sizeof(s.web_password) - 1] = '\0';
    }
  }
  if (!doc["ui_lang"].isNull()) {
    char prev[4];
    strncpy(prev, s.ui_lang, sizeof(prev) - 1);
    prev[sizeof(prev) - 1] = '\0';
    copyJsonString(doc["ui_lang"], s.ui_lang, sizeof(s.ui_lang));
    if (strncmp(prev, s.ui_lang, sizeof(prev)) != 0) {
      display_changed = true;
    }
  }
  if (!doc["temp_unit"].isNull()) {
    char prev[2];
    strncpy(prev, s.temp_unit, sizeof(prev) - 1);
    prev[sizeof(prev) - 1] = '\0';
    copyJsonString(doc["temp_unit"], s.temp_unit, sizeof(s.temp_unit));
    if (strncmp(prev, s.temp_unit, sizeof(prev)) != 0) {
      display_changed = true;
    }
  }
  if (!doc["device_name"].isNull()) {
    char prev[kDeviceNameMax + 1];
    strncpy(prev, s.device_name, sizeof(prev) - 1);
    prev[sizeof(prev) - 1] = '\0';
    copyJsonString(doc["device_name"], s.device_name, sizeof(s.device_name));
    if (strncmp(prev, s.device_name, sizeof(prev)) != 0) {
      name_changed = true;
      display_changed = true;
    }
  }
  if (!doc["web_url"].isNull()) {
    copyJsonString(doc["web_url"], s.web_url, sizeof(s.web_url));
    if (!netValidWebUrl(s.web_url)) {
      sendJson(400, "{\"ok\":false,\"error\":\"invalid web_url\"}");
      return;
    }
    display_changed = true;
  }
  if (!doc["ipv6_mode"].isNull()) {
    copyJsonString(doc["ipv6_mode"], s.ipv6_mode, sizeof(s.ipv6_mode));
    net_changed = true;
  }
  if (!doc["ipv6_addr"].isNull()) {
    copyJsonString(doc["ipv6_addr"], s.ipv6_addr, sizeof(s.ipv6_addr));
    net_changed = true;
  }
  if (!doc["ipv6_prefix"].isNull()) {
    s.ipv6_prefix = doc["ipv6_prefix"].as<uint8_t>();
    net_changed = true;
  }
  if (!doc["ipv6_gw"].isNull()) {
    copyJsonString(doc["ipv6_gw"], s.ipv6_gw, sizeof(s.ipv6_gw));
    net_changed = true;
  }
  if (!doc["ipv6_dns"].isNull()) {
    copyJsonString(doc["ipv6_dns"], s.ipv6_dns, sizeof(s.ipv6_dns));
    net_changed = true;
  }
  if (strcmp(s.ipv6_mode, "static") == 0) {
    IPAddress parsed;
    if (!netParseIpv6(s.ipv6_addr, parsed) || !netValidIpv6Prefix(s.ipv6_prefix)) {
      sendJson(400, "{\"ok\":false,\"error\":\"invalid ipv6 static address\"}");
      return;
    }
    if (s.ipv6_gw[0] && !netParseIpv6(s.ipv6_gw, parsed)) {
      sendJson(400, "{\"ok\":false,\"error\":\"invalid ipv6 gateway\"}");
      return;
    }
    if (s.ipv6_dns[0] && !netParseIpv6(s.ipv6_dns, parsed)) {
      sendJson(400, "{\"ok\":false,\"error\":\"invalid ipv6 dns\"}");
      return;
    }
  }

  settingsSave(s);
  mqttReload();
  webhookReload();
  sen55ApplyFanAutoClean(s.fan_auto_clean);
  if (wifi_changed || (net_changed && settingsHasWifi())) {
    wifiApplyNewCredentials();
  } else if (name_changed) {
    wifiApplyHostname();
  }
  if (display_changed) {
    epaperRequest(DisplayPage::Dashboard, true);
  }
  sendJson(200, "{\"ok\":true}");
}

static void handleWifiScan() {
  if (!requireAuth()) {
    return;
  }
  const bool want_status = g_server.hasArg("status") && g_server.arg("status") != "0";
  const bool want_rescan = g_server.hasArg("rescan") && g_server.arg("rescan") != "0";
  if (want_rescan) {
    wifiScanRequestRescan();
  }
  if (want_status || want_rescan) {
    static char json[2304];
    wifiScanStatusJson(json, sizeof(json));
    sendJson(200, json);
    return;
  }
  sendJson(200, wifiScanCache());
}

static void sendOtaStatusJson(int code) {
  OtaStatus ota = otaStatusSnapshot();
  JsonDocument doc;
  doc["ok"] = code < 400;
  doc["current_version"] = ota.current_version;
  doc["latest_version"] = ota.latest_version;
  doc["update_available"] = ota.update_available;
  doc["checking"] = ota.checking;
  doc["updating"] = ota.updating;
  doc["progress"] = ota.progress;
  doc["error"] = ota.error;
  doc["message"] = ota.error;
  doc["download_url"] = ota.download_url;
  doc["last_check"] = ota.last_check;
  doc["last_check_unix"] = ota.last_check_unix;
  String out;
  serializeJson(doc, out);
  g_server.send(code, "application/json", out);
}

static void handleOtaCheck() {
  if (!requireAuth()) {
    return;
  }
  otaRequestCheck();
  sendOtaStatusJson(200);
}

static void handleOtaInstall() {
  if (!requireAuth()) {
    return;
  }
  if (!otaRequestInstall()) {
    sendOtaStatusJson(409);
    return;
  }
  sendOtaStatusJson(200);
}

static void handleWifiStatus() {
  if (!requireAuth()) {
    return;
  }
  char ip[16];
  char reason[96];
  wifiTestIp(ip, sizeof(ip));
  jsonEscape(reason, sizeof(reason), wifiTestReason());
  char json[256];
  snprintf(json, sizeof(json), "{\"state\":\"%s\",\"ip\":\"%s\",\"reason\":\"%s\",\"ap\":%s}",
           wifiTestStateName(), ip, reason, wifiIsApMode() ? "true" : "false");
  sendJson(200, json);
}

static void handleOtaFinished() {
  if (!requireAuth()) {
    return;
  }
  g_server.sendHeader("Connection", "close");
  if (Update.hasError()) {
    epaperResumeAfterOtaFailure();
    g_server.send(500, "text/plain", "OTA failed");
  } else {
    appStateSetPage(DisplayPage::Reboot);
    epaperRequest(DisplayPage::Reboot, true);
    g_server.send(200, "text/plain", "OK, rebooting");
    delay(500);
    // Keep NVS intact: disconnect STA without erasing credentials, then reboot.
    WiFi.disconnect(false, false);
    historyFlush();
    delay(kOtaRebootSettleMs);
    ESP.restart();
  }
}

static void handleOtaUpload() {
  HTTPUpload &upload = g_server.upload();
  if (upload.status == UPLOAD_FILE_START) {
    if (!requireAuth()) {
      return;
    }
    Serial.printf("OTA start: %s\n", upload.filename.c_str());
    epaperPauseForOta();
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
      Update.printError(Serial);
    }
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
      Update.printError(Serial);
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    if (!Update.end(true)) {
      Update.printError(Serial);
    } else {
      Serial.printf("OTA success: %u bytes\n", upload.totalSize);
    }
  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    Update.end();
    epaperResumeAfterOtaFailure();
  }
}

static void handleSen55Clean() {
  if (!sen55StartFanCleaning()) {
    sendJson(500, "{\"ok\":false,\"error\":\"fan clean failed\"}");
    return;
  }
  sendJson(200, "{\"ok\":true}");
}

static void handleHistoryCsv() {
  g_server.sendHeader("Content-Disposition", "attachment; filename=\"airquality-history.csv\"");
  g_server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  g_server.send(200, "text/csv", "");
  g_server.sendContent("timestamp,temp,humidity,voc,nox,pm1,pm25,pm4,pm10\n");
  uint16_t n = historyCount();
  char line[160];
  for (uint16_t i = 0; i < n; i++) {
    HistorySample s{};
    if (!historyGet(i, s)) {
      break;
    }
    auto f = [](int16_t x10) -> float {
      return (x10 == INT16_MIN) ? NAN : (x10 / 10.0f);
    };
    snprintf(line, sizeof(line), "%lu,%.1f,%.1f,%d,%d,%.1f,%.1f,%.1f,%.1f\n", (unsigned long)s.ts,
             f(s.temp_x10), f(s.rh_x10), (int)s.voc, (int)s.nox, f(s.pm1_x10), f(s.pm25_x10),
             f(s.pm4_x10), f(s.pm10_x10));
    g_server.sendContent(line);
    if ((i & 31) == 0) {
      yield();
    }
  }
  g_server.sendContent("");
}

static void handleConfigExport() {
  if (!requireAuth()) {
    return;
  }
  Settings s = settingsGet();
  JsonDocument doc;
  doc["wifi_ssid"] = s.wifi_ssid;
  doc["mqtt_enabled"] = s.mqtt_enabled;
  doc["mqtt_host"] = s.mqtt_host;
  doc["mqtt_port"] = s.mqtt_port;
  doc["mqtt_user"] = s.mqtt_user;
  doc["webhook_enabled"] = s.webhook_enabled;
  doc["webhook_url"] = s.webhook_url;
  doc["webhook_interval"] = s.webhook_interval_s;
  doc["temp_offset"] = s.temp_offset_c;
  doc["full_refresh_every"] = s.full_refresh_every;
  doc["temp_min"] = s.temp_min;
  doc["temp_max"] = s.temp_max;
  doc["humidity_min"] = s.humidity_min;
  doc["humidity_max"] = s.humidity_max;
  doc["voc_max"] = s.voc_max;
  doc["nox_max"] = s.nox_max;
  doc["pm1_max"] = s.pm1_max;
  doc["pm25_max"] = s.pm25_max;
  doc["pm4_max"] = s.pm4_max;
  doc["pm10_max"] = s.pm10_max;
  doc["temp_info_min"] = s.temp_info_min;
  doc["temp_info_max"] = s.temp_info_max;
  doc["humidity_info_min"] = s.humidity_info_min;
  doc["humidity_info_max"] = s.humidity_info_max;
  doc["voc_info_max"] = s.voc_info_max;
  doc["nox_info_max"] = s.nox_info_max;
  doc["pm1_info_max"] = s.pm1_info_max;
  doc["pm25_info_max"] = s.pm25_info_max;
  doc["pm4_info_max"] = s.pm4_info_max;
  doc["pm10_info_max"] = s.pm10_info_max;
  doc["hysteresis_pct"] = s.hysteresis_pct;
  doc["fan_auto_clean"] = s.fan_auto_clean;
  doc["use_dhcp"] = s.use_dhcp;
  doc["static_ip"] = s.static_ip;
  doc["gateway"] = s.gateway;
  doc["subnet"] = s.subnet;
  doc["dns"] = s.dns;
  doc["web_user"] = s.web_user;
  doc["ui_lang"] = s.ui_lang;
  doc["temp_unit"] = s.temp_unit;
  doc["device_name"] = s.device_name;
  doc["web_url"] = s.web_url;
  doc["ipv6_mode"] = s.ipv6_mode;
  doc["ipv6_addr"] = s.ipv6_addr;
  doc["ipv6_prefix"] = s.ipv6_prefix;
  doc["ipv6_gw"] = s.ipv6_gw;
  doc["ipv6_dns"] = s.ipv6_dns;
  String out;
  serializeJsonPretty(doc, out);
  g_server.sendHeader("Content-Disposition", "attachment; filename=\"airquality-config.json\"");
  g_server.send(200, "application/json", out);
}

static void handleConfigImport() {
  if (!requireAuth()) {
    return;
  }
  if (!g_server.hasArg("plain")) {
    sendJson(400, "{\"ok\":false,\"error\":\"missing body\"}");
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, g_server.arg("plain"))) {
    sendJson(400, "{\"ok\":false,\"error\":\"invalid json\"}");
    return;
  }
  Settings s = settingsGet();
  if (!doc["wifi_ssid"].isNull()) {
    copyJsonString(doc["wifi_ssid"], s.wifi_ssid, sizeof(s.wifi_ssid));
  }
  if (!doc["wifi_password"].isNull()) {
    char tmp[kPassMax + 1];
    copyJsonString(doc["wifi_password"], tmp, sizeof(tmp));
    if (tmp[0] != '\0') {
      strncpy(s.wifi_password, tmp, sizeof(s.wifi_password) - 1);
      s.wifi_password[sizeof(s.wifi_password) - 1] = '\0';
    }
  }
  if (!doc["mqtt_enabled"].isNull()) {
    s.mqtt_enabled = doc["mqtt_enabled"].as<bool>();
  }
  if (!doc["mqtt_host"].isNull()) {
    copyJsonString(doc["mqtt_host"], s.mqtt_host, sizeof(s.mqtt_host));
  }
  if (!doc["mqtt_port"].isNull()) {
    s.mqtt_port = doc["mqtt_port"].as<uint16_t>();
  }
  if (!doc["mqtt_user"].isNull()) {
    copyJsonString(doc["mqtt_user"], s.mqtt_user, sizeof(s.mqtt_user));
  }
  if (!doc["mqtt_password"].isNull()) {
    char tmp[kMqttPassMax + 1];
    copyJsonString(doc["mqtt_password"], tmp, sizeof(tmp));
    if (tmp[0] != '\0') {
      strncpy(s.mqtt_password, tmp, sizeof(s.mqtt_password) - 1);
      s.mqtt_password[sizeof(s.mqtt_password) - 1] = '\0';
    }
  }
  if (!doc["webhook_enabled"].isNull()) {
    s.webhook_enabled = doc["webhook_enabled"].as<bool>();
  }
  if (!doc["webhook_url"].isNull()) {
    copyJsonString(doc["webhook_url"], s.webhook_url, sizeof(s.webhook_url));
  }
  if (!doc["webhook_interval"].isNull()) {
    s.webhook_interval_s = doc["webhook_interval"].as<uint16_t>();
  }
  if (!doc["temp_offset"].isNull()) {
    s.temp_offset_c = doc["temp_offset"].as<float>();
  }
  if (!doc["full_refresh_every"].isNull()) {
    s.full_refresh_every = doc["full_refresh_every"].as<uint8_t>();
  }
  if (!doc["temp_min"].isNull()) s.temp_min = doc["temp_min"].as<float>();
  if (!doc["temp_max"].isNull()) s.temp_max = doc["temp_max"].as<float>();
  if (!doc["humidity_min"].isNull()) s.humidity_min = doc["humidity_min"].as<float>();
  if (!doc["humidity_max"].isNull()) s.humidity_max = doc["humidity_max"].as<float>();
  if (!doc["voc_max"].isNull()) s.voc_max = doc["voc_max"].as<float>();
  if (!doc["nox_max"].isNull()) s.nox_max = doc["nox_max"].as<float>();
  if (!doc["pm1_max"].isNull()) s.pm1_max = doc["pm1_max"].as<float>();
  if (!doc["pm25_max"].isNull()) s.pm25_max = doc["pm25_max"].as<float>();
  if (!doc["pm4_max"].isNull()) s.pm4_max = doc["pm4_max"].as<float>();
  if (!doc["pm10_max"].isNull()) s.pm10_max = doc["pm10_max"].as<float>();
  if (!doc["temp_info_min"].isNull()) s.temp_info_min = doc["temp_info_min"].as<float>();
  if (!doc["temp_info_max"].isNull()) s.temp_info_max = doc["temp_info_max"].as<float>();
  if (!doc["humidity_info_min"].isNull()) s.humidity_info_min = doc["humidity_info_min"].as<float>();
  if (!doc["humidity_info_max"].isNull()) s.humidity_info_max = doc["humidity_info_max"].as<float>();
  if (!doc["voc_info_max"].isNull()) s.voc_info_max = doc["voc_info_max"].as<float>();
  if (!doc["nox_info_max"].isNull()) s.nox_info_max = doc["nox_info_max"].as<float>();
  if (!doc["pm1_info_max"].isNull()) s.pm1_info_max = doc["pm1_info_max"].as<float>();
  if (!doc["pm25_info_max"].isNull()) s.pm25_info_max = doc["pm25_info_max"].as<float>();
  if (!doc["pm4_info_max"].isNull()) s.pm4_info_max = doc["pm4_info_max"].as<float>();
  if (!doc["pm10_info_max"].isNull()) s.pm10_info_max = doc["pm10_info_max"].as<float>();
  if (!doc["hysteresis_pct"].isNull()) s.hysteresis_pct = doc["hysteresis_pct"].as<float>();
  if (!doc["fan_auto_clean"].isNull()) s.fan_auto_clean = doc["fan_auto_clean"].as<bool>();
  if (!doc["use_dhcp"].isNull()) s.use_dhcp = doc["use_dhcp"].as<bool>();
  if (!doc["static_ip"].isNull()) copyJsonString(doc["static_ip"], s.static_ip, sizeof(s.static_ip));
  if (!doc["gateway"].isNull()) copyJsonString(doc["gateway"], s.gateway, sizeof(s.gateway));
  if (!doc["subnet"].isNull()) copyJsonString(doc["subnet"], s.subnet, sizeof(s.subnet));
  if (!doc["dns"].isNull()) copyJsonString(doc["dns"], s.dns, sizeof(s.dns));
  if (!doc["web_user"].isNull()) copyJsonString(doc["web_user"], s.web_user, sizeof(s.web_user));
  if (!doc["web_password_clear"].isNull() && doc["web_password_clear"].as<bool>()) {
    s.web_password[0] = '\0';
  } else if (!doc["web_password"].isNull()) {
    char tmp[kPassMax + 1];
    copyJsonString(doc["web_password"], tmp, sizeof(tmp));
    if (tmp[0] != '\0') {
      strncpy(s.web_password, tmp, sizeof(s.web_password) - 1);
      s.web_password[sizeof(s.web_password) - 1] = '\0';
    }
  }
  if (!doc["ui_lang"].isNull()) {
    copyJsonString(doc["ui_lang"], s.ui_lang, sizeof(s.ui_lang));
  }
  if (!doc["temp_unit"].isNull()) {
    copyJsonString(doc["temp_unit"], s.temp_unit, sizeof(s.temp_unit));
  }
  if (!doc["device_name"].isNull()) {
    copyJsonString(doc["device_name"], s.device_name, sizeof(s.device_name));
  }
  if (!doc["web_url"].isNull()) {
    copyJsonString(doc["web_url"], s.web_url, sizeof(s.web_url));
    if (!netValidWebUrl(s.web_url)) {
      sendJson(400, "{\"ok\":false,\"error\":\"invalid web_url\"}");
      return;
    }
  }
  if (!doc["ipv6_mode"].isNull()) copyJsonString(doc["ipv6_mode"], s.ipv6_mode, sizeof(s.ipv6_mode));
  if (!doc["ipv6_addr"].isNull()) copyJsonString(doc["ipv6_addr"], s.ipv6_addr, sizeof(s.ipv6_addr));
  if (!doc["ipv6_prefix"].isNull()) s.ipv6_prefix = doc["ipv6_prefix"].as<uint8_t>();
  if (!doc["ipv6_gw"].isNull()) copyJsonString(doc["ipv6_gw"], s.ipv6_gw, sizeof(s.ipv6_gw));
  if (!doc["ipv6_dns"].isNull()) copyJsonString(doc["ipv6_dns"], s.ipv6_dns, sizeof(s.ipv6_dns));
  settingsSave(s);
  mqttReload();
  webhookReload();
  sen55ApplyFanAutoClean(s.fan_auto_clean);
  wifiApplyHostname();
  if (settingsHasWifi()) {
    wifiApplyNewCredentials();
  }
  epaperRequest(DisplayPage::Dashboard, true);
  sendJson(200, "{\"ok\":true}");
}

static void handleFactoryReset() {
  if (!requireAuth()) {
    return;
  }
  settingsResetAll();
  wifiPortalResetCredentials();
  sendJson(200, "{\"ok\":true,\"rebooting\":true}");
  g_reboot_at = millis() + 500;
}

static void handleTouch() {
  if (!requireAuth()) {
    return;
  }
  const int raw = touchRawLevel();
  const bool pressed = touchIsPressed();
  char json[160];
  snprintf(json, sizeof(json),
           "{\"pressed\":%s,\"raw\":%d,\"armed\":%s,\"press_count\":%lu,\"last_press_ms\":%lu}",
           pressed ? "true" : "false", raw, touchIsArmed() ? "true" : "false",
           (unsigned long)touchPressCount(), (unsigned long)touchLastPressMs());
  sendJson(200, json);
}

static void handleTouchPress() {
  if (!requireAuth()) {
    return;
  }
  if (!touchTriggerShortPress()) {
    sendJson(409, "{\"ok\":false,\"error\":\"touch ignored during OTA\"}");
    return;
  }
  sendJson(200, "{\"ok\":true,\"action\":\"short_press\"}");
}

static void handleNotFound() {
  if (wifiIsApMode()) {
    handleCaptive();
    return;
  }
  g_server.send(404, "text/plain", "Not found");
}

void webBegin() {
  g_server.on("/", HTTP_GET, handleRoot);
  g_server.on("/api/status", HTTP_GET, handleStatus);
  g_server.on("/api/history", HTTP_GET, handleHistory);
  g_server.on("/api/refresh", HTTP_POST, handleRefresh);
  g_server.on("/api/settings", HTTP_GET, handleGetSettings);
  g_server.on("/api/settings", HTTP_POST, handlePostSettings);
  g_server.on("/api/touch", HTTP_GET, handleTouch);
  g_server.on("/api/touch/press", HTTP_POST, handleTouchPress);
  g_server.on("/api/wifi/scan", HTTP_GET, handleWifiScan);
  g_server.on("/api/wifi/status", HTTP_GET, handleWifiStatus);
  g_server.on("/api/ota/check", HTTP_POST, handleOtaCheck);
  g_server.on("/api/ota/install", HTTP_POST, handleOtaInstall);
  g_server.on("/api/sen55/clean", HTTP_POST, handleSen55Clean);
  g_server.on("/api/history.csv", HTTP_GET, handleHistoryCsv);
  g_server.on("/api/config/export", HTTP_GET, handleConfigExport);
  g_server.on("/api/config/import", HTTP_POST, handleConfigImport);
  g_server.on("/api/factory-reset", HTTP_POST, handleFactoryReset);
  g_server.on("/update", HTTP_POST, handleOtaFinished, handleOtaUpload);

  g_server.on("/generate_204", HTTP_GET, handleCaptive);
  g_server.on("/hotspot-detect.html", HTTP_GET, handleRoot);
  g_server.on("/connecttest.txt", HTTP_GET, handleCaptive);
  g_server.on("/ncsi.txt", HTTP_GET, handleCaptive);
  g_server.on("/canonical.html", HTTP_GET, handleCaptive);
  g_server.onNotFound(handleNotFound);
  g_server.begin();
  Serial.println("HTTP server started on port 80");
}

void webLoop() {
  g_server.handleClient();
  if (g_reboot_at != 0 && (int32_t)(millis() - g_reboot_at) >= 0) {
    Serial.println("Factory reset complete, rebooting");
    delay(20);
    ESP.restart();
  }
}

void webReload() {}
