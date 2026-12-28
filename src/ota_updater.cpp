#include "ota_updater.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Update.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <esp_task_wdt.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "app_state.h"
#include "config.h"
#include "epaper.h"
#include "history.h"
#include "net_util.h"
#include "wifi_portal.h"

static SemaphoreHandle_t g_mutex = nullptr;
static TaskHandle_t g_task = nullptr;
static OtaStatus g_status{};
static volatile bool g_check_requested = false;
static volatile bool g_install_requested = false;
static volatile bool g_check_running = false;

static void lock() {
  if (g_mutex) {
    xSemaphoreTake(g_mutex, portMAX_DELAY);
  }
}

static void unlock() {
  if (g_mutex) {
    xSemaphoreGive(g_mutex);
  }
}

static void setError(const char *msg) {
  lock();
  strncpy(g_status.error, msg ? msg : "", sizeof(g_status.error) - 1);
  g_status.error[sizeof(g_status.error) - 1] = '\0';
  unlock();
}

static void stripV(const char *in, char *out, size_t len) {
  if (!in) {
    out[0] = '\0';
    return;
  }
  if (in[0] == 'v' || in[0] == 'V') {
    in++;
  }
  strncpy(out, in, len - 1);
  out[len - 1] = '\0';
}

static bool parseSemver(const char *in, int &maj, int &min, int &pat) {
  char buf[24];
  stripV(in, buf, sizeof(buf));
  maj = min = pat = 0;
  return sscanf(buf, "%d.%d.%d", &maj, &min, &pat) >= 1;
}

static bool isNewer(const char *latest, const char *current) {
  int lmaj, lmin, lpat, cmaj, cmin, cpat;
  if (!parseSemver(latest, lmaj, lmin, lpat) || !parseSemver(current, cmaj, cmin, cpat)) {
    return false;
  }
  if (lmaj != cmaj) {
    return lmaj > cmaj;
  }
  if (lmin != cmin) {
    return lmin > cmin;
  }
  return lpat > cpat;
}

static void applyGithubHeaders(HTTPClient &http) {
  char ua[48];
  snprintf(ua, sizeof(ua), "AirQuality-Station/%s", kFirmwareVersion);
  http.addHeader("User-Agent", ua);
  http.addHeader("Accept", "application/vnd.github+json");
  http.addHeader("X-GitHub-Api-Version", "2022-11-28");
  static const char *kCollect[] = {"X-RateLimit-Remaining", "X-RateLimit-Reset", "Retry-After",
                                   "X-RateLimit-Limit"};
  http.collectHeaders(kCollect, 4);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(15000);
  http.setReuse(false);
}

class BoundedPrint : public Stream {
 public:
  BoundedPrint(char *buf, size_t cap) : buf_(buf), cap_(cap), used_(0) {
    if (buf_ && cap_) {
      buf_[0] = '\0';
    }
  }
  size_t write(uint8_t c) override { return write(&c, 1); }
  size_t write(const uint8_t *data, size_t n) override {
    if (!buf_ || cap_ == 0) {
      return 0;
    }
    if (used_ + n >= cap_) {
      overflow_ = true;
      n = (used_ < cap_ - 1) ? (cap_ - 1 - used_) : 0;
    }
    if (n) {
      memcpy(buf_ + used_, data, n);
      used_ += n;
      buf_[used_] = '\0';
    }
    return n;
  }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  size_t used() const { return used_; }
  bool overflow() const { return overflow_; }

 private:
  char *buf_;
  size_t cap_;
  size_t used_;
  bool overflow_ = false;
};

static void formatRateLimitError(HTTPClient &http, int code, char *err, size_t err_len) {
  const String remaining = http.header("X-RateLimit-Remaining");
  const String reset = http.header("X-RateLimit-Reset");
  if ((code == 403 || code == 429) && remaining == "0" && reset.length()) {
    const time_t reset_ts = (time_t)reset.toInt();
    struct tm tmv {};
    char when[24] = "";
    if (reset_ts > 1700000000) {
      localtime_r(&reset_ts, &tmv);
      strftime(when, sizeof(when), "%H:%M", &tmv);
    }
    if (when[0]) {
      snprintf(err, err_len, "GitHub API rate-limited. Try again after %s.", when);
    } else {
      snprintf(err, err_len, "GitHub API rate-limited (HTTP %d). Try again later.", code);
    }
    return;
  }
  if (code == 403 || code == 429) {
    snprintf(err, err_len, "GitHub API refused the request (HTTP %d).", code);
    return;
  }
  if (code < 0) {
    snprintf(err, err_len, "GitHub connection failed (%d). Check internet / IPv4 DNS.", code);
    return;
  }
  snprintf(err, err_len, "GitHub HTTP %d", code);
}

static bool parseReleaseJson(const char *json, char *tag, size_t tag_len, char *url, size_t url_len,
                             char *err, size_t err_len) {
  JsonDocument filter;
  filter["tag_name"] = true;
  filter["message"] = true;
  filter["assets"][0]["name"] = true;
  filter["assets"][0]["browser_download_url"] = true;
  JsonDocument doc;
  DeserializationError jerr = deserializeJson(doc, json, DeserializationOption::Filter(filter));
  if (jerr) {
    snprintf(err, err_len, "Invalid GitHub JSON (%s)", jerr.c_str());
    return false;
  }

  const char *tag_name = doc["tag_name"] | "";
  if (!tag_name[0]) {
    const char *msg = doc["message"] | "";
    if (msg[0]) {
      snprintf(err, err_len, "GitHub: %s", msg);
    } else {
      snprintf(err, err_len, "GitHub response had no release tag");
    }
    return false;
  }
  strncpy(tag, tag_name, tag_len - 1);
  tag[tag_len - 1] = '\0';

  JsonArray assets = doc["assets"].as<JsonArray>();
  for (JsonObject asset : assets) {
    const char *name = asset["name"] | "";
    if (strcmp(name, kGithubOtaAssetName) == 0) {
      const char *dl = asset["browser_download_url"] | "";
      strncpy(url, dl, url_len - 1);
      url[url_len - 1] = '\0';
      break;
    }
  }
  if (!url[0]) {
    snprintf(err, err_len, "Release has no firmware.ota.bin asset");
    return false;
  }
  err[0] = '\0';
  return true;
}

static bool fetchLatestReleaseOnce(char *tag, size_t tag_len, char *url, size_t url_len, char *err,
                                   size_t err_len) {
  tag[0] = '\0';
  url[0] = '\0';
  PreferIpv4ClientSecure client;
  client.setInsecure();
  HTTPClient http;
  if (!http.begin(client, kGithubLatestReleaseUrl)) {
    snprintf(err, err_len, "HTTP/TLS download error (GitHub request failed)");
    return false;
  }
  applyGithubHeaders(http);
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    formatRateLimitError(http, code, err, err_len);
    http.end();
    return false;
  }

  // Read through HTTPClient so Content-Length and chunked bodies are decoded.
  // Parsing the raw WiFiClient stream skipped that decoder and could yield a
  // JSON object without tag_name, which surfaced as "Release tag missing."
  static char body[12288];
  BoundedPrint sink(body, sizeof(body));
  const int written = http.writeToStream(&sink);
  http.end();
  if (written < 0) {
    snprintf(err, err_len, "GitHub body read failed (%d)", written);
    return false;
  }
  if (sink.overflow() || sink.used() == 0) {
    snprintf(err, err_len, sink.used() == 0 ? "GitHub returned an empty body"
                                            : "GitHub response was too large to parse");
    return false;
  }
  return parseReleaseJson(body, tag, tag_len, url, url_len, err, err_len);
}

static bool fetchLatestRelease(char *tag, size_t tag_len, char *url, size_t url_len, char *err,
                               size_t err_len) {
  if (fetchLatestReleaseOnce(tag, tag_len, url, url_len, err, err_len)) {
    return true;
  }
  Serial.printf("OTA check failed (%s), retrying once\n", err);
  delay(400);
  return fetchLatestReleaseOnce(tag, tag_len, url, url_len, err, err_len);
}

static void recordLastCheckLocked() {
  g_status.last_check_unix = wifiUnixTime();
  g_status.last_check[0] = '\0';
  if (g_status.last_check_unix) {
    wifiFormatTime(g_status.last_check, sizeof(g_status.last_check), "%Y-%m-%d %H:%M");
  }
}

static void runCheck() {
  lock();
  if (g_check_running) {
    unlock();
    return;
  }
  g_check_running = true;
  g_status.checking = true;
  g_status.error[0] = '\0';
  unlock();

  if (!wifiIsConnected()) {
    lock();
    g_status.checking = false;
    g_check_running = false;
    strncpy(g_status.error, "Wi-Fi is not connected", sizeof(g_status.error) - 1);
    recordLastCheckLocked();
    unlock();
    return;
  }

  char tag[24];
  char url[256];
  char err[160];
  bool ok = fetchLatestRelease(tag, sizeof(tag), url, sizeof(url), err, sizeof(err));

  lock();
  g_status.checking = false;
  g_check_running = false;
  recordLastCheckLocked();
  if (!ok) {
    strncpy(g_status.error, err, sizeof(g_status.error) - 1);
    g_status.update_available = false;
  } else {
    strncpy(g_status.latest_version, tag, sizeof(g_status.latest_version) - 1);
    strncpy(g_status.download_url, url, sizeof(g_status.download_url) - 1);
    g_status.update_available = isNewer(tag, kFirmwareVersion);
    g_status.error[0] = '\0';
    Serial.printf("OTA check: latest %s available=%s\n", g_status.latest_version,
                  g_status.update_available ? "yes" : "no");
  }
  unlock();
}

static void runInstall() {
  char url[256];
  lock();
  strncpy(url, g_status.download_url, sizeof(url) - 1);
  url[sizeof(url) - 1] = '\0';
  bool can = g_status.update_available && url[0];
  g_status.updating = true;
  g_status.progress = 0;
  unlock();
  if (!can) {
    lock();
    g_status.updating = false;
    strncpy(g_status.error, "No newer GitHub release found (run Check for Update first)",
            sizeof(g_status.error) - 1);
    unlock();
    return;
  }
  if (!wifiIsConnected()) {
    lock();
    g_status.updating = false;
    strncpy(g_status.error, "Wi-Fi is not connected", sizeof(g_status.error) - 1);
    unlock();
    return;
  }

  epaperPauseForOta();

  PreferIpv4ClientSecure client;
  client.setInsecure();
  HTTPClient http;
  if (!http.begin(client, url)) {
    epaperResumeAfterOtaFailure();
    lock();
    g_status.updating = false;
    strncpy(g_status.error, "HTTP/TLS download error (could not start GitHub download)",
            sizeof(g_status.error) - 1);
    unlock();
    return;
  }
  applyGithubHeaders(http);
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    http.end();
    epaperResumeAfterOtaFailure();
    lock();
    g_status.updating = false;
    snprintf(g_status.error, sizeof(g_status.error), "HTTP/TLS download error (HTTP %d)", code);
    unlock();
    return;
  }

  int total = http.getSize();
  if (!Update.begin(total > 0 ? (size_t)total : UPDATE_SIZE_UNKNOWN)) {
    http.end();
    epaperResumeAfterOtaFailure();
    lock();
    g_status.updating = false;
    snprintf(g_status.error, sizeof(g_status.error), "Flash Update.begin() failed: %s",
             Update.errorString());
    unlock();
    return;
  }

  WiFiClient *stream = http.getStreamPtr();
  uint8_t buf[1024];
  size_t written = 0;
  uint32_t last_data = millis();
  bool write_ok = true;
  while (http.connected() && (total <= 0 || written < (size_t)total)) {
    size_t avail = stream->available();
    if (avail) {
      int n = stream->readBytes(buf, avail > sizeof(buf) ? sizeof(buf) : avail);
      if (n <= 0) {
        break;
      }
      if (Update.write(buf, (size_t)n) != (size_t)n) {
        write_ok = false;
        break;
      }
      written += (size_t)n;
      last_data = millis();
      lock();
      if (total > 0) {
        g_status.progress = (uint8_t)((written * 100UL) / (size_t)total);
        if (g_status.progress > 100) {
          g_status.progress = 100;
        }
      }
      unlock();
    } else {
      if (millis() - last_data > 20000) {
        write_ok = false;
        break;
      }
      delay(1);
    }
    esp_task_wdt_reset();
  }
  http.end();

  const bool size_ok = write_ok && written > 0 && (total <= 0 || written == (size_t)total);
  if (!size_ok || !Update.end(true)) {
    const char *flash_err = Update.errorString();
    Update.abort();
    epaperResumeAfterOtaFailure();
    lock();
    g_status.updating = false;
    if (!size_ok) {
      snprintf(g_status.error, sizeof(g_status.error), "Firmware write failed: %s",
               flash_err && flash_err[0] ? flash_err : "incomplete download");
    } else {
      snprintf(g_status.error, sizeof(g_status.error), "Flash Update.end() failed: %s",
               flash_err && flash_err[0] ? flash_err : "unknown flash error");
    }
    unlock();
    return;
  }

  lock();
  g_status.progress = 100;
  g_status.updating = false;
  unlock();
  Serial.printf("GitHub OTA success: %u bytes, rebooting\n", (unsigned)written);
  appStateSetPage(DisplayPage::Reboot);
  epaperRequest(DisplayPage::Reboot, true);
  delay(800);
  // Update writes only the inactive OTA app slot; NVS is left untouched.
  WiFi.disconnect(false, false);
  historyFlush();
  delay(kOtaRebootSettleMs);
  ESP.restart();
}

static void otaTask(void *arg) {
  (void)arg;
  esp_task_wdt_add(NULL);
  uint32_t connected_since = 0;
  uint32_t last_check = 0;
  bool first_check_done = false;

  for (;;) {
    if (g_install_requested) {
      g_install_requested = false;
      runInstall();
    } else if (g_check_requested) {
      g_check_requested = false;
      runCheck();
      last_check = millis();
      first_check_done = true;
    } else if (wifiIsConnected() && !wifiIsApMode()) {
      if (connected_since == 0) {
        connected_since = millis();
      }
      if (!first_check_done && (millis() - connected_since) >= kOtaCheckAfterConnectMs) {
        runCheck();
        first_check_done = true;
        last_check = millis();
      } else if (first_check_done && (millis() - last_check) >= kOtaCheckIntervalMs) {
        runCheck();
        last_check = millis();
      }
    } else if (!wifiIsConnected()) {
      connected_since = 0;
    }
    esp_task_wdt_reset();
    vTaskDelay(pdMS_TO_TICKS(250));
  }
}

void otaUpdaterBegin() {
  g_mutex = xSemaphoreCreateMutex();
  memset(&g_status, 0, sizeof(g_status));
  strncpy(g_status.current_version, kFirmwareVersion, sizeof(g_status.current_version) - 1);
  if (xTaskCreate(otaTask, "ota_upd", kOtaTaskStack, nullptr, 1, &g_task) != pdPASS) {
    g_task = nullptr;
    snprintf(g_status.error, sizeof(g_status.error),
             "Not enough free heap to start OTA task (free: %u B)",
             (unsigned)ESP.getFreeHeap());
    Serial.println(g_status.error);
  }
}

void otaRequestCheck() {
  if (!g_task) {
    lock();
    g_status.checking = false;
    snprintf(g_status.error, sizeof(g_status.error),
             "Not enough free heap to start OTA task (free: %u B)",
             (unsigned)ESP.getFreeHeap());
    unlock();
    return;
  }
  lock();
  if (g_check_running || g_status.checking || g_status.updating) {
    unlock();
    return;
  }
  g_status.checking = true;
  g_status.error[0] = '\0';
  unlock();
  g_check_requested = true;
}

static void setInstallErrorLocked(const char *msg) {
  strncpy(g_status.error, msg ? msg : "", sizeof(g_status.error) - 1);
  g_status.error[sizeof(g_status.error) - 1] = '\0';
}

bool otaRequestInstall() {
  if (!wifiIsConnected()) {
    lock();
    setInstallErrorLocked("Wi-Fi is not connected");
    unlock();
    return false;
  }

  lock();
  if (!g_task) {
    char heap_err[160];
    snprintf(heap_err, sizeof(heap_err), "Not enough free heap to start OTA task (free: %u B)",
             (unsigned)ESP.getFreeHeap());
    setInstallErrorLocked(heap_err);
    unlock();
    return false;
  }
  if (g_status.updating) {
    setInstallErrorLocked("An OTA update is already in progress");
    unlock();
    return false;
  }
  if (g_status.checking) {
    setInstallErrorLocked("Update check is still running — please wait a moment");
    unlock();
    return false;
  }
  if (!g_status.update_available) {
    setInstallErrorLocked("No newer GitHub release found (run Check for Update first)");
    unlock();
    return false;
  }
  if (g_status.download_url[0] == '\0') {
    setInstallErrorLocked("Release is missing firmware.ota.bin download URL");
    unlock();
    return false;
  }
  g_status.updating = true;
  g_status.progress = 0;
  g_status.error[0] = '\0';
  unlock();
  g_install_requested = true;
  return true;
}

OtaStatus otaStatusSnapshot() {
  lock();
  OtaStatus copy = g_status;
  unlock();
  return copy;
}

bool otaUpdateAvailable() { return otaStatusSnapshot().update_available; }
