#include "web_ui.h"

#include <ArduinoJson.h>
#include <Update.h>
#include <WebServer.h>
#include <WiFi.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "app_state.h"
#include "config.h"
#include "epaper.h"
#include "history.h"
#include "mqtt_ha.h"
#include "settings.h"
#include "webhook.h"
#include "wifi_portal.h"

static WebServer g_server(kHttpPort);

static const char INDEX_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8"/>
<meta name="viewport" content="width=device-width,initial-scale=1"/>
<title>AirQuality Station</title>
<style>
body{font-family:system-ui,sans-serif;margin:0;background:#0f172a;color:#e2e8f0}
header{padding:16px 20px;background:#1e293b;display:flex;justify-content:space-between;align-items:center}
h1{font-size:1.2rem;margin:0}
main{padding:16px;display:grid;gap:16px;max-width:980px;margin:auto}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(140px,1fr));gap:10px}
.card{background:#1e293b;border-radius:10px;padding:12px}
.card .l{font-size:.8rem;color:#94a3b8}
.card .v{font-size:1.4rem;font-weight:700}
form,section{background:#1e293b;border-radius:10px;padding:14px}
label{display:block;margin:.4rem 0 .15rem;color:#94a3b8;font-size:.85rem}
input,button,select{width:100%;padding:8px;border-radius:6px;border:1px solid #334155;background:#0f172a;color:#e2e8f0;box-sizing:border-box}
button{cursor:pointer;background:#2563eb;border:none;font-weight:600;margin-top:10px}
.row{display:grid;grid-template-columns:1fr 1fr;gap:10px}
small{color:#94a3b8}
</style>
</head>
<body>
<header>
  <h1>AirQuality Station</h1>
  <small id="meta">loading…</small>
</header>
<main>
  <div class="grid" id="readings"></div>
  <section>
    <button onclick="refreshDisplay()">Refresh display</button>
  </section>
  <form id="settings" onsubmit="saveSettings(event)">
    <h2>Settings</h2>
    <div class="row">
      <div><label>Wi-Fi SSID</label><input name="wifi_ssid" id="wifi_ssid"/></div>
      <div><label>Wi-Fi password</label><input name="wifi_password" id="wifi_password" type="password" placeholder="unchanged if empty"/></div>
    </div>
    <div class="row">
      <div><label>MQTT enabled</label><select name="mqtt_enabled" id="mqtt_enabled"><option value="0">No</option><option value="1">Yes</option></select></div>
      <div><label>MQTT host</label><input name="mqtt_host" id="mqtt_host"/></div>
    </div>
    <div class="row">
      <div><label>MQTT port</label><input name="mqtt_port" id="mqtt_port" type="number"/></div>
      <div><label>MQTT user</label><input name="mqtt_user" id="mqtt_user"/></div>
    </div>
    <label>MQTT password</label><input name="mqtt_password" id="mqtt_password" type="password" placeholder="unchanged if empty"/>
    <div class="row">
      <div><label>Webhook enabled</label><select name="webhook_enabled" id="webhook_enabled"><option value="0">No</option><option value="1">Yes</option></select></div>
      <div><label>Webhook URL</label><input name="webhook_url" id="webhook_url"/></div>
    </div>
    <div class="row">
      <div><label>Temperature offset (°C)</label><input name="temp_offset" id="temp_offset" type="number" step="0.1" min="-10" max="10"/></div>
      <div><label>Full refresh every N updates</label><input name="full_refresh_every" id="full_refresh_every" type="number" min="1" max="120"/></div>
    </div>
    <button type="submit">Save settings</button>
    <small id="saveMsg"></small>
  </form>
  <section>
    <h2>Firmware update</h2>
    <input type="file" id="fw" accept=".bin"/>
    <button onclick="uploadFw()">Upload firmware</button>
    <small id="otaMsg"></small>
  </section>
</main>
<script>
const keys=[["temperature","Temp °C"],["humidity","RH %"],["voc","VOC"],["nox","NOx"],["pm1","PM1.0"],["pm25","PM2.5"],["pm4","PM4.0"],["pm10","PM10"]];
function fmt(v){return (v===null||v===undefined||Number.isNaN(v))?"--":Number(v).toFixed(1)}
async function loadStatus(){
  const s=await fetch("/api/status").then(r=>r.json());
  document.getElementById("meta").textContent=`${s.ip} · ${s.wifi?"WiFi":"AP"} · MQTT ${s.mqtt?"on":"off"} · ${s.firmware}`;
  document.getElementById("readings").innerHTML=keys.map(([k,l])=>`<div class="card"><div class="l">${l}</div><div class="v">${fmt(s[k])}</div></div>`).join("");
}
async function loadSettings(){
  const s=await fetch("/api/settings").then(r=>r.json());
  for (const k of ["wifi_ssid","mqtt_host","mqtt_port","mqtt_user","webhook_url","temp_offset","full_refresh_every"]) {
    if (document.getElementById(k)) document.getElementById(k).value=s[k]??"";
  }
  document.getElementById("mqtt_enabled").value=s.mqtt_enabled? "1":"0";
  document.getElementById("webhook_enabled").value=s.webhook_enabled? "1":"0";
}
async function saveSettings(ev){
  ev.preventDefault();
  const body={
    wifi_ssid:wifi_ssid.value,
    mqtt_enabled:mqtt_enabled.value==="1",
    mqtt_host:mqtt_host.value,
    mqtt_port:Number(mqtt_port.value||1883),
    mqtt_user:mqtt_user.value,
    webhook_enabled:webhook_enabled.value==="1",
    webhook_url:webhook_url.value,
    temp_offset:Number(temp_offset.value||0),
    full_refresh_every:Number(full_refresh_every.value||30)
  };
  if (wifi_password.value) body.wifi_password=wifi_password.value;
  if (mqtt_password.value) body.mqtt_password=mqtt_password.value;
  const r=await fetch("/api/settings",{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify(body)});
  document.getElementById("saveMsg").textContent=r.ok?"Saved":"Save failed";
}
async function refreshDisplay(){await fetch("/api/refresh",{method:"POST"});}
async function uploadFw(){
  const f=document.getElementById("fw").files[0];
  if(!f){return;}
  const fd=new FormData(); fd.append("firmware", f);
  document.getElementById("otaMsg").textContent="Uploading…";
  const r=await fetch("/update",{method:"POST",body:fd});
  document.getElementById("otaMsg").textContent=await r.text();
}
loadStatus(); loadSettings(); setInterval(loadStatus,5000);
</script>
</body>
</html>
)HTML";

static void sendJson(int code, const char *json) {
  g_server.send(code, "application/json", json);
}

static void handleRoot() {
  if (wifiIsApMode()) {
    g_server.send_P(200, "text/html", INDEX_HTML);
    return;
  }
  g_server.send_P(200, "text/html", INDEX_HTML);
}

static void handleCaptive() {
  g_server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
  g_server.send(302, "text/plain", "");
}

static void handleStatus() {
  AppState st = appStateSnapshot();
  Settings cfg = settingsGet();
  char json[kJsonStatusBytes];
  snprintf(json, sizeof(json),
           "{\"device\":\"%s\",\"firmware\":\"%s\",\"valid\":%s,"
           "\"pm1\":%.1f,\"pm25\":%.1f,\"pm4\":%.1f,\"pm10\":%.1f,"
           "\"humidity\":%.1f,\"temperature\":%.1f,\"voc\":%.0f,\"nox\":%.0f,"
           "\"temp_offset\":%.1f,\"full_refresh_every\":%u,"
           "\"rssi\":%d,\"uptime\":%lu,\"wifi\":%s,\"mqtt\":%s,\"ap\":%s,"
           "\"ip\":\"%s\",\"ssid\":\"%s\",\"mac\":\"%s\",\"history\":%u}",
           kHostname, kFirmwareVersion, st.readings.valid ? "true" : "false", st.readings.pm1,
           st.readings.pm25, st.readings.pm4, st.readings.pm10, st.readings.humidity,
           st.readings.temperature, st.readings.voc, st.readings.nox, cfg.temp_offset_c,
           (unsigned)cfg.full_refresh_every, (int)st.rssi,
           (unsigned long)((millis() - st.boot_ms) / 1000), st.wifi_connected ? "true" : "false",
           st.mqtt_connected ? "true" : "false", wifiIsApMode() ? "true" : "false", st.ip, st.ssid,
           st.mac, (unsigned)historyCount());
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
  Settings s = settingsGet();
  char json[768];
  snprintf(json, sizeof(json),
           "{\"wifi_ssid\":\"%s\",\"wifi_password_set\":%s,"
           "\"mqtt_enabled\":%s,\"mqtt_host\":\"%s\",\"mqtt_port\":%u,\"mqtt_user\":\"%s\","
           "\"mqtt_password_set\":%s,\"webhook_enabled\":%s,\"webhook_url\":\"%s\","
           "\"temp_offset\":%.1f,\"full_refresh_every\":%u}",
           s.wifi_ssid, s.wifi_password[0] ? "true" : "false", s.mqtt_enabled ? "true" : "false",
           s.mqtt_host, (unsigned)s.mqtt_port, s.mqtt_user, s.mqtt_password[0] ? "true" : "false",
           s.webhook_enabled ? "true" : "false", s.webhook_url, s.temp_offset_c,
           (unsigned)s.full_refresh_every);
  sendJson(200, json);
}

static void handlePostSettings() {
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
  if (!doc["wifi_ssid"].isNull()) {
    char tmp[kSsidMax + 1];
    copyJsonString(doc["wifi_ssid"], tmp, sizeof(tmp));
    if (strncmp(tmp, s.wifi_ssid, sizeof(tmp)) != 0) {
      wifi_changed = true;
    }
    strncpy(s.wifi_ssid, tmp, sizeof(s.wifi_ssid) - 1);
  }
  if (!doc["wifi_password"].isNull()) {
    copyJsonString(doc["wifi_password"], s.wifi_password, sizeof(s.wifi_password));
    wifi_changed = true;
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
    copyJsonString(doc["mqtt_password"], s.mqtt_password, sizeof(s.mqtt_password));
  }
  if (!doc["webhook_enabled"].isNull()) {
    s.webhook_enabled = doc["webhook_enabled"].as<bool>();
  }
  if (!doc["webhook_url"].isNull()) {
    copyJsonString(doc["webhook_url"], s.webhook_url, sizeof(s.webhook_url));
  }
  if (!doc["temp_offset"].isNull()) {
    s.temp_offset_c = doc["temp_offset"].as<float>();
  }
  if (!doc["full_refresh_every"].isNull()) {
    s.full_refresh_every = doc["full_refresh_every"].as<uint8_t>();
  }

  settingsSave(s);
  mqttReload();
  webhookReload();
  if (wifi_changed) {
    wifiApplyNewCredentials();
  }
  sendJson(200, "{\"ok\":true}");
}

static void handleOtaFinished() {
  g_server.sendHeader("Connection", "close");
  if (Update.hasError()) {
    epaperResumeAfterOtaFailure();
    g_server.send(500, "text/plain", "OTA failed");
  } else {
    appStateSetPage(DisplayPage::Reboot);
    epaperRequest(DisplayPage::Reboot, true);
    g_server.send(200, "text/plain", "OK, rebooting");
    delay(500);
    ESP.restart();
  }
}

static void handleOtaUpload() {
  HTTPUpload &upload = g_server.upload();
  if (upload.status == UPLOAD_FILE_START) {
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

void webLoop() { g_server.handleClient(); }

void webReload() {}
