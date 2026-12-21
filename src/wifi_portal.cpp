#include "wifi_portal.h"

#include <DNSServer.h>
#include <ESPmDNS.h>
#include <WiFi.h>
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

static void fillMac() {
  uint8_t mac[6];
  WiFi.macAddress(mac);
  char buf[18];
  snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4],
           mac[5]);
  appStateSetMac(buf);
}

static void startAp() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(kApSsid);
  delay(100);
  g_dns.start(53, "*", WiFi.softAPIP());
  g_ap_mode = true;
  g_sta_connecting = false;
  char ip[16];
  snprintf(ip, sizeof(ip), "%s", WiFi.softAPIP().toString().c_str());
  appStateSetWifi(false, ip, kApSsid, 0);
  Serial.printf("Captive portal AP '%s' at %s\n", kApSsid, ip);
}

static void startSta() {
  Settings s = settingsGet();
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(kHostname);
  WiFi.begin(s.wifi_ssid, s.wifi_password);
  g_sta_connecting = true;
  g_connect_started = millis();
  g_ap_mode = false;
  Serial.printf("Connecting to WiFi SSID '%s'\n", s.wifi_ssid);
}

static void onStaConnected() {
  g_sta_connecting = false;
  g_ap_mode = false;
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

  if (g_sta_connecting) {
    if (millis() - g_connect_started > kWifiConnectTimeoutMs) {
      Serial.println("WiFi STA timeout, starting AP fallback");
      startAp();
    }
    return;
  }

  // Lost connection: retry, then AP fallback
  if (millis() - g_last_retry > kWifiRetryMs) {
    g_last_retry = millis();
    if (settingsHasWifi()) {
      startSta();
    } else {
      startAp();
    }
  }
}

bool wifiIsConnected() { return WiFi.status() == WL_CONNECTED && !g_ap_mode; }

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
  if (g_ap_mode) {
    snprintf(buf, len, "%s", WiFi.softAPIP().toString().c_str());
  } else if (WiFi.status() == WL_CONNECTED) {
    snprintf(buf, len, "%s", WiFi.localIP().toString().c_str());
  } else {
    snprintf(buf, len, "0.0.0.0");
  }
}

void wifiSsid(char *buf, size_t len) {
  if (g_ap_mode) {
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

void wifiApplyNewCredentials() {
  g_mdns_started = false;
  MDNS.end();
  if (g_ap_mode) {
    g_dns.stop();
    WiFi.softAPdisconnect(true);
    g_ap_mode = false;
  }
  if (settingsHasWifi()) {
    startSta();
  } else {
    startAp();
  }
}
