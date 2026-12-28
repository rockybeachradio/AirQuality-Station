#include "wifi_portal.h"

#include <DNSServer.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include <esp_netif.h>
#include <mdns.h>
#include <stdio.h>
#include <strings.h>
#include <string.h>
#include <time.h>

#include "app_state.h"
#include "config.h"
#include "net_util.h"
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
static uint8_t g_sta_boot_attempts = 0;
static uint32_t g_ap_sta_retry_at = 0;
static bool g_ipv6_static_applied = false;
static uint32_t g_ipv6_wait_started = 0;

struct ScanNet {
  char ssid[kSsidMax + 1];
  int32_t rssi;
  bool secure;
};

static char g_scan_cache[2048] = "[]";
static ScanNet g_scan_nets[kWifiScanMax];
static bool g_scanning = false;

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

static size_t jsonEscapeAppend(char *dst, size_t dst_len, size_t used, const char *src);

static void buildScanCache(int n) {
  uint8_t count = 0;
  if (n < 0) {
    n = 0;
  }

  for (int i = 0; i < n; i++) {
    String ssid = WiFi.SSID(i);
    if (ssid.length() == 0) {
      continue;
    }
    int32_t rssi = WiFi.RSSI(i);
    bool secure = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
    int found = -1;
    for (uint8_t j = 0; j < count; j++) {
      if (strncmp(g_scan_nets[j].ssid, ssid.c_str(), kSsidMax) == 0) {
        found = (int)j;
        break;
      }
    }
    if (found >= 0) {
      if (rssi > g_scan_nets[found].rssi) {
        g_scan_nets[found].rssi = rssi;
        g_scan_nets[found].secure = secure;
      }
      continue;
    }
    if (count >= kWifiScanMax) {
      continue;
    }
    strncpy(g_scan_nets[count].ssid, ssid.c_str(), kSsidMax);
    g_scan_nets[count].ssid[kSsidMax] = '\0';
    g_scan_nets[count].rssi = rssi;
    g_scan_nets[count].secure = secure;
    count++;
  }

  for (uint8_t i = 0; i < count; i++) {
    for (uint8_t j = (uint8_t)(i + 1); j < count; j++) {
      if (g_scan_nets[j].rssi > g_scan_nets[i].rssi) {
        ScanNet tmp = g_scan_nets[i];
        g_scan_nets[i] = g_scan_nets[j];
        g_scan_nets[j] = tmp;
      }
    }
  }

  size_t used = 0;
  g_scan_cache[used++] = '[';
  g_scan_cache[used] = '\0';
  for (uint8_t i = 0; i < count; i++) {
    if (used + 48 >= sizeof(g_scan_cache)) {
      break;
    }
    if (i) {
      g_scan_cache[used++] = ',';
    }
    used += (size_t)snprintf(g_scan_cache + used, sizeof(g_scan_cache) - used, "{\"ssid\":\"");
    used = jsonEscapeAppend(g_scan_cache, sizeof(g_scan_cache), used, g_scan_nets[i].ssid);
    used += (size_t)snprintf(g_scan_cache + used, sizeof(g_scan_cache) - used,
                             "\",\"rssi\":%d,\"secure\":%s}", (int)g_scan_nets[i].rssi,
                             g_scan_nets[i].secure ? "true" : "false");
  }
  if (used + 2 < sizeof(g_scan_cache)) {
    g_scan_cache[used++] = ']';
    g_scan_cache[used] = '\0';
  } else {
    strncpy(g_scan_cache, "[]", sizeof(g_scan_cache) - 1);
    g_scan_cache[sizeof(g_scan_cache) - 1] = '\0';
  }
}

static void precacheWifiScan() {
  Serial.println("Pre-caching Wi-Fi scan before AP start");
  WiFi.mode(WIFI_STA);
  delay(50);
  int n = WiFi.scanNetworks(false, false);
  buildScanCache(n);
  WiFi.scanDelete();
  g_scanning = false;
}

static void wifiScanPoll() {
  if (!g_scanning) {
    return;
  }
  int16_t n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) {
    return;
  }
  if (n >= 0) {
    buildScanCache(n);
  }
  WiFi.scanDelete();
  g_scanning = false;
}

static void startAp() {
  if (g_scanning) {
    WiFi.scanDelete();
    g_scanning = false;
  }
  if (!g_ap_mode) {
    precacheWifiScan();
  }
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(kApSsid);
  delay(100);
  g_dns.start(53, "*", WiFi.softAPIP());
  g_ap_mode = true;
  g_sta_connecting = false;
  g_ap_shutdown_at = 0;
  g_ap_sta_retry_at = millis() + kWifiApStaRetryMs;
  char ip[16];
  snprintf(ip, sizeof(ip), "%s", WiFi.softAPIP().toString().c_str());
  appStateSetWifi(false, ip, kApSsid, 0);
  Serial.printf("Captive portal AP '%s' at %s\n", kApSsid, ip);
}

static void currentHostname(char *buf, size_t len) {
  settingsMdnsHostname(buf, len);
  if (!buf[0]) {
    strncpy(buf, kHostname, len - 1);
    buf[len - 1] = '\0';
  }
}

static bool ipv6Enabled() {
  Settings s = settingsGet();
  return strcmp(s.ipv6_mode, "off") != 0;
}

static void prepareIpv6() {
  g_ipv6_static_applied = false;
  g_ipv6_wait_started = 0;
  if (ipv6Enabled()) {
    WiFi.enableIPv6(true);
  } else {
    WiFi.enableIPv6(false);
  }
}

static void wifiAnnounceMdnsIpv6() {
  if (!g_mdns_started || !ipv6Enabled()) {
    return;
  }
  esp_netif_t *netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
  if (!netif) {
    return;
  }
  mdns_netif_action(netif, MDNS_EVENT_ENABLE_IP6);
  mdns_netif_action(netif, MDNS_EVENT_ANNOUNCE_IP6);
}

void wifiApplyIpv6Config() {
  Settings s = settingsGet();
  if (strcmp(s.ipv6_mode, "static") != 0 || !s.ipv6_addr[0]) {
    return;
  }
  if (WiFi.status() != WL_CONNECTED) {
    return;
  }
  IPAddress addr;
  if (!netParseIpv6(s.ipv6_addr, addr)) {
    Serial.println("Static IPv6 address invalid");
    return;
  }
  esp_netif_t *netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
  if (!netif) {
    return;
  }
  const String link_local = WiFi.linkLocalIPv6().toString();
  if (!link_local.length() || link_local == "0.0.0.0" || link_local.indexOf(':') < 0) {
    if (g_ipv6_wait_started == 0) {
      g_ipv6_wait_started = millis();
    }
    if ((millis() - g_ipv6_wait_started) < 8000) {
      return;
    }
  }

  esp_ip6_addr_t ip6{};
  if (esp_netif_str_to_ip6(s.ipv6_addr, &ip6) != ESP_OK) {
    Serial.println("Static IPv6 parse failed");
    return;
  }
  esp_err_t err = esp_netif_add_ip6_address(netif, ip6, true);
  if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
    Serial.printf("Static IPv6 add failed: %s\n", esp_err_to_name(err));
  } else {
    Serial.printf("Static IPv6 %s/%u applied\n", s.ipv6_addr, (unsigned)s.ipv6_prefix);
  }

  if (s.ipv6_dns[0]) {
    IPAddress dns;
    if (netParseIpv6(s.ipv6_dns, dns)) {
      esp_netif_dns_info_t info{};
      info.ip.type = ESP_IPADDR_TYPE_V6;
      memcpy(info.ip.u_addr.ip6.addr, (uint8_t *)&dns[0], 16);
      esp_netif_set_dns_info(netif, ESP_NETIF_DNS_BACKUP, &info);
    }
  }
  g_ipv6_static_applied = true;
}

int wifiIpv6Json(char *buf, size_t len) {
  if (!buf || len < 8) {
    return 0;
  }
  buf[0] = '[';
  buf[1] = ']';
  buf[2] = '\0';
  if (WiFi.status() != WL_CONNECTED || !ipv6Enabled()) {
    return 2;
  }
  esp_netif_t *netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
  if (!netif) {
    return 2;
  }
  esp_ip6_addr_t addrs[kIpv6AddrMax];
  int n = esp_netif_get_all_ip6(netif, addrs);
  if (n <= 0) {
    return 2;
  }
  size_t used = 0;
  buf[used++] = '[';
  Settings s = settingsGet();
  for (int i = 0; i < n; i++) {
    char text[48];
    IPAddress ip(IPv6, (const uint8_t *)addrs[i].addr, addrs[i].zone);
    snprintf(text, sizeof(text), "%s", ip.toString().c_str());
    const char *type = "other";
    const esp_ip6_addr_type_t t = esp_netif_ip6_get_addr_type(&addrs[i]);
    if (t == ESP_IP6_ADDR_IS_LINK_LOCAL) {
      type = "link_local";
    } else if (t == ESP_IP6_ADDR_IS_UNIQUE_LOCAL) {
      type = "ula";
    } else if (t == ESP_IP6_ADDR_IS_GLOBAL) {
      type = "global";
    }
    const bool is_static = s.ipv6_addr[0] && strcasecmp(text, s.ipv6_addr) == 0;
    if (used + 96 >= len) {
      break;
    }
    used += (size_t)snprintf(buf + used, len - used, "%s{\"addr\":\"%s\",\"type\":\"%s\",\"static\":%s}",
                             (used > 1) ? "," : "", text, type, is_static ? "true" : "false");
  }
  if (used + 2 < len) {
    buf[used++] = ']';
    buf[used] = '\0';
  }
  return (int)used;
}

void wifiIpv6Summary(char *buf, size_t len) {
  if (!buf || len == 0) {
    return;
  }
  buf[0] = '\0';
  if (WiFi.status() != WL_CONNECTED || !ipv6Enabled()) {
    return;
  }
  const String global = WiFi.globalIPv6().toString();
  const String link = WiFi.linkLocalIPv6().toString();
  if (global.indexOf(':') >= 0) {
    snprintf(buf, len, "%s", global.c_str());
  } else if (link.indexOf(':') >= 0) {
    snprintf(buf, len, "%s", link.c_str());
  }
}

bool wifiResolveNtpIpv4(char *s1, size_t n1, char *s2, size_t n2, char *s3, size_t n3) {
  IPAddress a, b, c;
  bool ok = false;
  if (s1 && n1) {
    if (netResolvePreferIpv4(kNtpServer1, a) && a.type() == IPv4) {
      snprintf(s1, n1, "%s", a.toString().c_str());
      ok = true;
    } else {
      snprintf(s1, n1, "%s", kNtpServer1);
    }
  }
  if (s2 && n2) {
    if (netResolvePreferIpv4(kNtpServer2, b) && b.type() == IPv4) {
      snprintf(s2, n2, "%s", b.toString().c_str());
    } else {
      snprintf(s2, n2, "%s", kNtpServer2);
    }
  }
  if (s3 && n3) {
    if (netResolvePreferIpv4(kNtpServer3, c) && c.type() == IPv4) {
      snprintf(s3, n3, "%s", c.toString().c_str());
    } else {
      snprintf(s3, n3, "%s", kNtpServer3);
    }
  }
  return ok;
}

static void beginStaConnect() {
  Settings s = settingsGet();
  wifiApplyNetworkConfig();
  prepareIpv6();
  char host[33];
  currentHostname(host, sizeof(host));
  WiFi.setHostname(host);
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
  g_sta_boot_attempts = 0;
  g_ap_sta_retry_at = 0;
  char ip[16];
  snprintf(ip, sizeof(ip), "%s", WiFi.localIP().toString().c_str());
  char ssid[kSsidMax + 1];
  strncpy(ssid, WiFi.SSID().c_str(), sizeof(ssid) - 1);
  ssid[sizeof(ssid) - 1] = '\0';
  appStateSetWifi(true, ip, ssid, (int8_t)WiFi.RSSI());
  if (!g_mdns_started) {
    char host[33];
    currentHostname(host, sizeof(host));
    if (MDNS.begin(host)) {
      MDNS.addService("http", "tcp", kHttpPort);
      g_mdns_started = true;
      Serial.printf("mDNS: %s.local\n", host);
    }
  }
  wifiAnnounceMdnsIpv6();
  wifiStartNtp();
  wifiApplyIpv6Config();
  Serial.printf("WiFi connected, IP %s\n", ip);
  char v6[48];
  wifiIpv6Summary(v6, sizeof(v6));
  if (v6[0]) {
    Serial.printf("WiFi IPv6 %s\n", v6);
  }
  if (!g_scanning && strcmp(g_scan_cache, "[]") == 0) {
    wifiScanRequestRescan();
  }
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
  g_sta_boot_attempts = 0;
  if (settingsHasWifi()) {
    startSta();
  } else {
    startAp();
  }
}

void wifiLoop() {
  wifiScanPoll();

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
    // Keep serving the captive portal, but never trap a station that still
    // has saved credentials. Retry STA in the background and drop the AP
    // once the LAN association succeeds.
    if (settingsHasWifi() && g_test_state != WifiTestState::Connecting) {
      if (WiFi.status() == WL_CONNECTED) {
        finishApAfterSuccess();
        return;
      }
      const bool ap_client_busy = WiFi.softAPgetStationNum() > 0;
      if (g_sta_connecting) {
        wl_status_t st = WiFi.status();
        g_last_sta_status = st;
        if (millis() - g_connect_started > kWifiConnectTimeoutMs) {
          g_sta_connecting = false;
          WiFi.disconnect(false, false);
          g_ap_sta_retry_at = millis() + kWifiApStaRetryMs;
        }
      } else if (!ap_client_busy &&
                 (g_ap_sta_retry_at == 0 || (int32_t)(millis() - g_ap_sta_retry_at) >= 0)) {
        if (WiFi.getMode() != WIFI_AP_STA) {
          WiFi.mode(WIFI_AP_STA);
        }
        beginStaConnect();
      }
    }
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
    if (!g_ipv6_static_applied) {
      wifiApplyIpv6Config();
    }
    static uint32_t last_mdns_v6 = 0;
    if (millis() - last_mdns_v6 > 15000) {
      last_mdns_v6 = millis();
      wifiAnnounceMdnsIpv6();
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
      g_sta_boot_attempts++;
      if (settingsHasWifi() && g_sta_boot_attempts < kWifiStaBootAttempts) {
        Serial.printf("WiFi STA attempt %u/%u timed out, retrying\n",
                      (unsigned)g_sta_boot_attempts, (unsigned)kWifiStaBootAttempts);
        WiFi.disconnect(false, false);
        beginStaConnect();
        return;
      }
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
  char n1[48];
  char n2[48];
  char n3[48];
  wifiResolveNtpIpv4(n1, sizeof(n1), n2, sizeof(n2), n3, sizeof(n3));
  configTzTime(kTimezone, n1, n2, n3);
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

void wifiMdnsHostname(char *buf, size_t len) { currentHostname(buf, len); }

void wifiApplyHostname() {
  char host[33];
  currentHostname(host, sizeof(host));
  WiFi.setHostname(host);
  if (g_mdns_started) {
    MDNS.end();
    g_mdns_started = false;
  }
  if (WiFi.status() == WL_CONNECTED) {
    if (MDNS.begin(host)) {
      MDNS.addService("http", "tcp", kHttpPort);
      g_mdns_started = true;
      Serial.printf("mDNS: %s.local\n", host);
    }
  }
  wifiAnnounceMdnsIpv6();
}

void wifiPortalResetCredentials() {
  settingsClearWifi();
  g_mdns_started = false;
  MDNS.end();
  WiFi.disconnect(true, true);
  WiFi.mode(WIFI_OFF);
  Serial.println("Wi-Fi credentials erased for factory reset");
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

const char *wifiScanCache() { return g_scan_cache; }

bool wifiScanBusy() { return g_scanning; }

void wifiScanRequestRescan() {
  if (g_scanning) {
    return;
  }
  wifi_mode_t mode = WiFi.getMode();
  if (mode == WIFI_AP || mode == WIFI_OFF) {
    WiFi.mode(WIFI_AP_STA);
  }
  int16_t started = WiFi.scanNetworks(true, false, false, 120);
  if (started == WIFI_SCAN_FAILED) {
    g_scanning = false;
    Serial.println("Async Wi-Fi scan failed to start");
    return;
  }
  g_scanning = true;
  if (started >= 0) {
    buildScanCache(started);
    WiFi.scanDelete();
    g_scanning = false;
  }
}

int wifiScanStatusJson(char *buf, size_t len) {
  if (!buf || len < 32) {
    return 0;
  }
  int n = snprintf(buf, len, "{\"scanning\":%s,\"networks\":%s}", g_scanning ? "true" : "false",
                   g_scan_cache);
  if (n < 0) {
    buf[0] = '\0';
    return 0;
  }
  if ((size_t)n >= len) {
    buf[len - 1] = '\0';
    return (int)(len - 1);
  }
  return n;
}

int wifiScanJson(char *buf, size_t len) {
  if (!buf || len < 4) {
    return 0;
  }
  strncpy(buf, g_scan_cache, len - 1);
  buf[len - 1] = '\0';
  return (int)strlen(buf);
}
