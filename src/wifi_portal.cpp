#include "wifi_portal.h"

#include <DNSServer.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "app_state.h"
#include "config.h"
#include "settings.h"

static DNSServer g_dns;
static bool g_ap_mode = false;
static bool g_sta_connecting = false;
static uint32_t g_connect_started = 0;
static uint32_t g_last_retry = 0;
static bool g_mdns_started = false;
static bool g_ntp_started = false;

static WifiTestState g_test_state = WifiTestState::Idle;
static char g_test_ip[16] = "";
static char g_test_reason[48] = "";
static uint32_t g_test_started = 0;
static uint32_t g_ap_shutdown_at = 0;
static bool g_keep_ap_on_fail = false;
static wl_status_t g_last_sta_status = WL_IDLE_STATUS;

static void fillMac() {
  uint8_t mac[6];
  WiFi.macAddress(mac);
  char buf[18];
  snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4],
           mac[5]);
  appStateSetMac(buf);
}

static bool parseIp(const char *text, IPAddress &out) {
  return text && text[0] && out.fromString(text);
}

void wifiApplyNetworkConfig() {
  Settings s = settingsGet();
  if (s.use_dhcp) {
    WiFi.config(IPAddress(0, 0, 0, 0), IPAddress(0, 0, 0, 0), IPAddress(0, 0, 0, 0),
                IPAddress(0, 0, 0, 0));
    return;
  }
  IPAddress ip;
  IPAddress gw;
  IPAddress mask;
  IPAddress dns;
  if (!parseIp(s.static_ip, ip) || !parseIp(s.gateway, gw) || !parseIp(s.subnet, mask)) {
    Serial.println("Static IP incomplete, falling back to DHCP");
    WiFi.config(IPAddress(0, 0, 0, 0), IPAddress(0, 0, 0, 0), IPAddress(0, 0, 0, 0),
                IPAddress(0, 0, 0, 0));
    return;
  }
  if (!parseIp(s.dns, dns)) {
    dns = gw;
  }
  WiFi.config(ip, gw, mask, dns);
}

static void startAp() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(kApSsid);
  delay(100);
  g_dns.start(53, "*", WiFi.softAPIP());
  g_ap_mode = true;
  g_sta_connecting = false;
  g_ap_shutdown_at = 0;
  char ip[16];
  snprintf(ip, sizeof(ip), "%s", WiFi.softAPIP().toString().c_str());
  appStateSetWifi(false, ip, kApSsid, 0);
  Serial.printf("Captive portal AP '%s' at %s\n", kApSsid, ip);
}

static void beginStaConnect() {
  Settings s = settingsGet();
  wifiApplyNetworkConfig();
  WiFi.setHostname(kHostname);
  WiFi.begin(s.wifi_ssid, s.wifi_password);
  g_sta_connecting = true;
  g_connect_started = millis();
  g_last_sta_status = WiFi.status();
  Serial.printf("Connecting to WiFi SSID '%s'\n", s.wifi_ssid);
}

static void startSta() {
  WiFi.mode(WIFI_STA);
  g_ap_mode = false;
  g_keep_ap_on_fail = false;
  beginStaConnect();
}

static void startApStaTest() {
  WiFi.mode(WIFI_AP_STA);
  if (!g_ap_mode) {
    WiFi.softAP(kApSsid);
    delay(80);
    g_dns.start(53, "*", WiFi.softAPIP());
    g_ap_mode = true;
  }
  g_keep_ap_on_fail = true;
  g_test_state = WifiTestState::Connecting;
  g_test_ip[0] = '\0';
  strncpy(g_test_reason, "Connecting", sizeof(g_test_reason) - 1);
  g_test_started = millis();
  g_ap_shutdown_at = 0;
  beginStaConnect();
  Serial.println("AP+STA Wi-Fi credential test started");
}

static void onStaConnected() {
  g_sta_connecting = false;
  char ip[16];
  snprintf(ip, sizeof(ip), "%s", WiFi.localIP().toString().c_str());
  char ssid[kSsidMax + 1];
  strncpy(ssid, WiFi.SSID().c_str(), sizeof(ssid) - 1);
  ssid[sizeof(ssid) - 1] = '\0';
  appStateSetWifi(true, ip, ssid, (int8_t)WiFi.RSSI());
  if (!g_mdns_started) {
    if (MDNS.begin(kMdnsName)) {
      MDNS.addService("http", "tcp", kHttpPort);
      g_mdns_started = true;
      Serial.println("mDNS: airquality-station.local");
    }
  }
  wifiStartNtp();
  Serial.printf("WiFi connected, IP %s\n", ip);
}

static void finishApAfterSuccess() {
  g_dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  g_ap_mode = false;
  g_keep_ap_on_fail = false;
  g_ap_shutdown_at = 0;
  onStaConnected();
  Serial.println("AP shut down after successful STA connection");
}

static const char *reasonFromStatus(wl_status_t st, bool timed_out) {
  if (st == WL_NO_SSID_AVAIL) {
    return "SSID not found";
  }
  if (st == WL_CONNECT_FAILED) {
    return "Authentication failed";
  }
  if (timed_out) {
    if (g_last_sta_status == WL_NO_SSID_AVAIL) {
      return "SSID not found";
    }
    if (g_last_sta_status == WL_CONNECT_FAILED) {
      return "Authentication failed";
    }
    return "Connection timeout";
  }
  return "Connection failed";
}

static void markTestFailed(const char *reason) {
  g_test_state = WifiTestState::Failed;
  g_sta_connecting = false;
  g_test_ip[0] = '\0';
  strncpy(g_test_reason, reason, sizeof(g_test_reason) - 1);
  g_test_reason[sizeof(g_test_reason) - 1] = '\0';
  WiFi.disconnect(false, false);
  if (g_keep_ap_on_fail || g_ap_mode) {
    if (!g_ap_mode) {
      startAp();
    } else {
      char ip[16];
      snprintf(ip, sizeof(ip), "%s", WiFi.softAPIP().toString().c_str());
      appStateSetWifi(false, ip, kApSsid, 0);
    }
  }
  Serial.printf("WiFi test failed: %s\n", g_test_reason);
}

static void markTestConnected() {
  g_test_state = WifiTestState::Connected;
  snprintf(g_test_ip, sizeof(g_test_ip), "%s", WiFi.localIP().toString().c_str());
  strncpy(g_test_reason, "Connected", sizeof(g_test_reason) - 1);
  onStaConnected();
  if (g_ap_mode) {
    g_ap_shutdown_at = millis() + kWifiApShutdownDelayMs;
  }
  Serial.printf("WiFi test connected, IP %s\n", g_test_ip);
}

void wifiBegin() {
  fillMac();
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  if (settingsHasWifi()) {
    startSta();
  } else {
    startAp();
  }
}

void wifiLoop() {
  if (g_ap_mode) {
    g_dns.processNextRequest();
  }

  if (g_ap_shutdown_at != 0 && millis() >= g_ap_shutdown_at) {
    if (WiFi.status() == WL_CONNECTED) {
      finishApAfterSuccess();
    } else {
      g_ap_shutdown_at = 0;
      markTestFailed("Connection lost");
    }
    return;
  }

  if (g_test_state == WifiTestState::Connecting) {
    wl_status_t st = WiFi.status();
    g_last_sta_status = st;
    if (st == WL_CONNECTED) {
      markTestConnected();
      return;
    }
    if (st == WL_NO_SSID_AVAIL) {
      markTestFailed("SSID not found");
      return;
    }
    if (st == WL_CONNECT_FAILED) {
      markTestFailed("Authentication failed");
      return;
    }
    uint32_t timeout = g_keep_ap_on_fail ? kWifiTestTimeoutMs : kWifiConnectTimeoutMs;
    if (millis() - g_test_started > timeout) {
      markTestFailed(reasonFromStatus(st, true));
    }
    return;
  }

  if (g_ap_mode && g_test_state != WifiTestState::Connected) {
    return;
  }

  if (WiFi.status() == WL_CONNECTED) {
    if (g_sta_connecting || !wifiIsConnected()) {
      onStaConnected();
    } else {
      char ip[16];
      snprintf(ip, sizeof(ip), "%s", WiFi.localIP().toString().c_str());
      appStateSetWifi(true, ip, WiFi.SSID().c_str(), (int8_t)WiFi.RSSI());
    }
    if (!wifiTimeSynced()) {
      time_t now = time(nullptr);
      if (now > 1700000000) {
        appStateSetTimeSynced(true);
      }
    }
    return;
  }

  if (g_ap_mode) {
    return;
  }

  if (g_sta_connecting) {
    wl_status_t st = WiFi.status();
    g_last_sta_status = st;
    if (millis() - g_connect_started > kWifiConnectTimeoutMs) {
      Serial.println("WiFi STA timeout, starting AP fallback");
      g_test_state = WifiTestState::Failed;
      strncpy(g_test_reason, reasonFromStatus(st, true), sizeof(g_test_reason) - 1);
      startAp();
    }
    return;
  }

  if (millis() - g_last_retry > kWifiRetryMs) {
    g_last_retry = millis();
    if (settingsHasWifi()) {
      startSta();
    } else {
      startAp();
    }
  }
}

bool wifiIsConnected() { return WiFi.status() == WL_CONNECTED; }

bool wifiIsApMode() { return g_ap_mode; }

void wifiStartNtp() {
  if (g_ntp_started) {
    return;
  }
  configTzTime(kTimezone, kNtpServer1, kNtpServer2, kNtpServer3);
  g_ntp_started = true;
}

bool wifiTimeSynced() {
  time_t now = time(nullptr);
  return now > 1700000000;
}

void wifiFormatTime(char *buf, size_t len, const char *fmt) {
  if (!buf || len == 0) {
    return;
  }
  buf[0] = '\0';
  time_t now = time(nullptr);
  if (now < 1700000000) {
    return;
  }
  struct tm tmv {};
  localtime_r(&now, &tmv);
  strftime(buf, len, fmt, &tmv);
}

uint32_t wifiUnixTime() {
  time_t now = time(nullptr);
  if (now < 1700000000) {
    return 0;
  }
  return (uint32_t)now;
}

int8_t wifiRssi() {
  if (!wifiIsConnected()) {
    return 0;
  }
  return (int8_t)WiFi.RSSI();
}

void wifiIp(char *buf, size_t len) {
  if (WiFi.status() == WL_CONNECTED) {
    snprintf(buf, len, "%s", WiFi.localIP().toString().c_str());
  } else if (g_ap_mode) {
    snprintf(buf, len, "%s", WiFi.softAPIP().toString().c_str());
  } else {
    snprintf(buf, len, "0.0.0.0");
  }
}

void wifiStaIp(char *buf, size_t len) {
  if (WiFi.status() == WL_CONNECTED) {
    snprintf(buf, len, "%s", WiFi.localIP().toString().c_str());
  } else {
    snprintf(buf, len, "");
  }
}

void wifiSsid(char *buf, size_t len) {
  if (g_ap_mode && WiFi.status() != WL_CONNECTED) {
    snprintf(buf, len, "%s", kApSsid);
  } else {
    snprintf(buf, len, "%s", WiFi.SSID().c_str());
  }
}

void wifiMac(char *buf, size_t len) {
  uint8_t mac[6];
  WiFi.macAddress(mac);
  snprintf(buf, len, "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

void wifiForgetAndStartAp() {
  settingsClearWifi();
  g_mdns_started = false;
  MDNS.end();
  WiFi.disconnect(true, true);
  if (g_ap_mode) {
    g_dns.stop();
    WiFi.softAPdisconnect(true);
    g_ap_mode = false;
  }
  g_test_state = WifiTestState::Idle;
  g_test_ip[0] = '\0';
  g_test_reason[0] = '\0';
  startAp();
  Serial.println("Wi-Fi credentials cleared, captive portal started");
}

void wifiApplyNewCredentials() {
  g_mdns_started = false;
  MDNS.end();
  if (!settingsHasWifi()) {
    if (g_ap_mode) {
      g_dns.stop();
      WiFi.softAPdisconnect(true);
      g_ap_mode = false;
    }
    startAp();
    return;
  }

  if (g_ap_mode) {
    startApStaTest();
    return;
  }

  WiFi.disconnect(false, false);
  g_test_state = WifiTestState::Connecting;
  g_test_ip[0] = '\0';
  strncpy(g_test_reason, "Connecting", sizeof(g_test_reason) - 1);
  g_test_started = millis();
  g_keep_ap_on_fail = false;
  startSta();
}

WifiTestState wifiTestState() { return g_test_state; }

const char *wifiTestStateName() {
  switch (g_test_state) {
    case WifiTestState::Connecting:
      return "connecting";
    case WifiTestState::Connected:
      return "connected";
    case WifiTestState::Failed:
      return "failed";
    case WifiTestState::Idle:
    default:
      return "idle";
  }
}

void wifiTestIp(char *buf, size_t len) {
  if (g_test_ip[0]) {
    snprintf(buf, len, "%s", g_test_ip);
  } else if (WiFi.status() == WL_CONNECTED) {
    snprintf(buf, len, "%s", WiFi.localIP().toString().c_str());
  } else {
    snprintf(buf, len, "");
  }
}

const char *wifiTestReason() { return g_test_reason; }

static size_t jsonEscapeAppend(char *dst, size_t dst_len, size_t used, const char *src) {
  if (!src) {
    return used;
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

int wifiScanJson(char *buf, size_t len) {
  if (!buf || len < 4) {
    return 0;
  }

  wifi_mode_t prev = WiFi.getMode();
  if (prev == WIFI_AP) {
    WiFi.mode(WIFI_AP_STA);
  }

  int n = WiFi.scanNetworks(false, false);
  struct ScanNet {
    char ssid[kSsidMax + 1];
    int32_t rssi;
    bool secure;
  };
  ScanNet nets[kWifiScanMax];
  uint8_t count = 0;

  for (int i = 0; i < n; i++) {
    String ssid = WiFi.SSID(i);
    if (ssid.length() == 0) {
      continue;
    }
    int32_t rssi = WiFi.RSSI(i);
    bool secure = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
    int found = -1;
    for (uint8_t j = 0; j < count; j++) {
      if (strncmp(nets[j].ssid, ssid.c_str(), kSsidMax) == 0) {
        found = (int)j;
        break;
      }
    }
    if (found >= 0) {
      if (rssi > nets[found].rssi) {
        nets[found].rssi = rssi;
        nets[found].secure = secure;
      }
      continue;
    }
    if (count >= kWifiScanMax) {
      continue;
    }
    strncpy(nets[count].ssid, ssid.c_str(), kSsidMax);
    nets[count].ssid[kSsidMax] = '\0';
    nets[count].rssi = rssi;
    nets[count].secure = secure;
    count++;
  }
  WiFi.scanDelete();

  for (uint8_t i = 0; i < count; i++) {
    for (uint8_t j = (uint8_t)(i + 1); j < count; j++) {
      if (nets[j].rssi > nets[i].rssi) {
        ScanNet tmp = nets[i];
        nets[i] = nets[j];
        nets[j] = tmp;
      }
    }
  }

  size_t used = 0;
  buf[used++] = '[';
  buf[used] = '\0';
  for (uint8_t i = 0; i < count; i++) {
    if (used + 48 >= len) {
      break;
    }
    if (i) {
      buf[used++] = ',';
    }
    used += (size_t)snprintf(buf + used, len - used, "{\"ssid\":\"");
    used = jsonEscapeAppend(buf, len, used, nets[i].ssid);
    used += (size_t)snprintf(buf + used, len - used, "\",\"rssi\":%d,\"secure\":%s}", (int)nets[i].rssi,
                             nets[i].secure ? "true" : "false");
  }
  if (used + 2 < len) {
    buf[used++] = ']';
    buf[used] = '\0';
  }
  return (int)used;
}
