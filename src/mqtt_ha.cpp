#include "mqtt_ha.h"

#include <PubSubClient.h>
#include <WiFi.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "alerts.h"
#include "app_state.h"
#include "climate.h"
#include "config.h"
#include "epaper.h"
#include "net_util.h"
#include "settings.h"
#include "wifi_portal.h"

static WiFiClient g_wifi;
static PubSubClient g_mqtt(g_wifi);
static uint32_t g_last_attempt = 0;
static uint32_t g_last_publish = 0;
static bool g_discovery_sent = false;

static void jsonEscapeName(char *dst, size_t dst_len, const char *src) {
  size_t used = 0;
  if (!dst || dst_len == 0) {
    return;
  }
  dst[0] = '\0';
  if (!src) {
    return;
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
}

static void deviceJson(char *buf, size_t len) {
  Settings s = settingsGet();
  char name[kDeviceNameMax * 2 + 1];
  jsonEscapeName(name, sizeof(name), s.device_name[0] ? s.device_name : kFriendlyName);
  snprintf(buf, len,
           "\"dev\":{\"ids\":[\"%s\"],\"name\":\"%s\",\"mf\":\"rockybeachradio\","
           "\"mdl\":\"ESP32-C6 SEN55\",\"sw\":\"%s\"}",
           kHostname, name, kFirmwareVersion);
}

static void publishDiscoverySensor(const char *object, const char *name, const char *unit,
                                   const char *device_class, const char *value_key,
                                   const char *state_class) {
  char topic[128];
  char payload[768];
  char dev[256];
  deviceJson(dev, sizeof(dev));
  snprintf(topic, sizeof(topic), "%s/sensor/%s/%s/config", kHaDiscoveryPrefix, kHostname, object);
  snprintf(payload, sizeof(payload),
           "{\"name\":\"%s\",\"uniq_id\":\"%s_%s\",\"stat_t\":\"%s/state\","
           "\"val_tpl\":\"{{ value_json.%s }}\",\"unit_of_meas\":\"%s\","
           "\"dev_cla\":\"%s\",\"stat_cla\":\"%s\",%s}",
           name, kHostname, object, kMqttBaseTopic, value_key, unit ? unit : "",
           device_class ? device_class : "", state_class ? state_class : "measurement", dev);
  g_mqtt.publish(topic, payload, true);
}

static void publishDiscoveryNumber(const char *object, const char *name, const char *cmd_key,
                                   float min_v, float max_v, float step) {
  char topic[128];
  char payload[768];
  char dev[256];
  deviceJson(dev, sizeof(dev));
  snprintf(topic, sizeof(topic), "%s/number/%s/%s/config", kHaDiscoveryPrefix, kHostname, object);
  snprintf(payload, sizeof(payload),
           "{\"name\":\"%s\",\"uniq_id\":\"%s_%s\",\"stat_t\":\"%s/state\","
           "\"cmd_t\":\"%s/cmd/%s\",\"val_tpl\":\"{{ value_json.%s }}\","
           "\"min\":%.1f,\"max\":%.1f,\"step\":%.1f,\"mode\":\"box\",%s}",
           name, kHostname, object, kMqttBaseTopic, kMqttBaseTopic, cmd_key, cmd_key, min_v, max_v,
           step, dev);
  g_mqtt.publish(topic, payload, true);
}

static void publishDiscoveryButton(const char *object, const char *name, const char *cmd) {
  char topic[128];
  char payload[512];
  char dev[256];
  deviceJson(dev, sizeof(dev));
  snprintf(topic, sizeof(topic), "%s/button/%s/%s/config", kHaDiscoveryPrefix, kHostname, object);
  snprintf(payload, sizeof(payload),
           "{\"name\":\"%s\",\"uniq_id\":\"%s_%s\",\"cmd_t\":\"%s/cmd/%s\","
           "\"payload_press\":\"PRESS\",%s}",
           name, kHostname, object, kMqttBaseTopic, cmd, dev);
  g_mqtt.publish(topic, payload, true);
}

static void publishDiscovery() {
  publishDiscoverySensor("pm1", "PM1.0", "µg/m³", "pm1", "pm1", "measurement");
  publishDiscoverySensor("pm25", "PM2.5", "µg/m³", "pm25", "pm25", "measurement");
  publishDiscoverySensor("pm4", "PM4.0", "µg/m³", "", "pm4", "measurement");
  publishDiscoverySensor("pm10", "PM10", "µg/m³", "pm10", "pm10", "measurement");
  publishDiscoverySensor("humidity", "Humidity", "%", "humidity", "humidity", "measurement");
  publishDiscoverySensor("temperature", "Temperature", "°C", "temperature", "temperature",
                         "measurement");
  publishDiscoverySensor("voc", "VOC Index", "", "", "voc", "measurement");
  publishDiscoverySensor("nox", "NOx Index", "", "", "nox", "measurement");
  publishDiscoverySensor("dew_point", "Dew Point", "°C", "temperature", "dew_point", "measurement");
  publishDiscoverySensor("abs_humidity", "Absolute Humidity", "g/m³", "", "abs_humidity",
                         "measurement");
  publishDiscoverySensor("air_quality_status", "Air Quality Status", "", "", "overall_status",
                         "measurement");
  publishDiscoverySensor("rssi", "WiFi RSSI", "dBm", "signal_strength", "rssi", "measurement");
  publishDiscoverySensor("uptime", "Uptime", "s", "duration", "uptime", "total_increasing");
  publishDiscoveryNumber("temp_offset", "Temperature offset", "temp_offset", kMinTempOffsetC,
                         kMaxTempOffsetC, 0.1f);
  publishDiscoveryNumber("full_refresh", "Full refresh every", "full_refresh", kMinFullRefreshEvery,
                         kMaxFullRefreshEvery, 1.0f);
  publishDiscoveryButton("refresh", "Display refresh", "refresh");
  g_discovery_sent = true;
}

void mqttPublishState() {
  if (!g_mqtt.connected()) {
    return;
  }
  AppState st = appStateSnapshot();
  Settings cfg = settingsGet();
  char payload[kJsonStatusBytes];
  uint32_t uptime = (millis() - st.boot_ms) / 1000;
  char dew_point[16];
  char abs_humidity[16];
  const float dew = climateDewPointC(st.readings.temperature, st.readings.humidity);
  const float ah = climateAbsHumidity(st.readings.temperature, st.readings.humidity);
  if (!st.readings.valid || isnan(dew)) {
    snprintf(dew_point, sizeof(dew_point), "null");
  } else {
    snprintf(dew_point, sizeof(dew_point), "%.1f", dew);
  }
  if (!st.readings.valid || isnan(ah)) {
    snprintf(abs_humidity, sizeof(abs_humidity), "null");
  } else {
    snprintf(abs_humidity, sizeof(abs_humidity), "%.1f", ah);
  }
  snprintf(payload, sizeof(payload),
           "{\"pm1\":%.1f,\"pm25\":%.1f,\"pm4\":%.1f,\"pm10\":%.1f,"
           "\"humidity\":%.1f,\"temperature\":%.1f,\"voc\":%.0f,\"nox\":%.0f,"
           "\"dew_point\":%s,\"abs_humidity\":%s,\"overall_status\":\"%s\","
           "\"rssi\":%d,\"uptime\":%lu,\"temp_offset\":%.1f,\"full_refresh\":%u,"
           "\"ip\":\"%s\",\"valid\":%s}",
           st.readings.pm1, st.readings.pm25, st.readings.pm4, st.readings.pm10, st.readings.humidity,
           st.readings.temperature, st.readings.voc, st.readings.nox, dew_point, abs_humidity,
           alertsOverallStatus(), (int)st.rssi, (unsigned long)uptime, cfg.temp_offset_c,
           (unsigned)cfg.full_refresh_every, st.ip, st.readings.valid ? "true" : "false");
  char topic[64];
  snprintf(topic, sizeof(topic), "%s/state", kMqttBaseTopic);
  g_mqtt.publish(topic, payload, true);
}

static void onMqttMessage(char *topic, byte *payload, unsigned int length) {
  char body[32];
  unsigned int n = length < sizeof(body) - 1 ? length : sizeof(body) - 1;
  memcpy(body, payload, n);
  body[n] = '\0';

  if (strstr(topic, "/cmd/refresh")) {
    appStateRequestFullRefresh();
    epaperRequest(DisplayPage::Dashboard, true);
    return;
  }
  if (strstr(topic, "/cmd/temp_offset")) {
    settingsSetTempOffset(atof(body));
    mqttPublishState();
    return;
  }
  if (strstr(topic, "/cmd/full_refresh")) {
    int v = atoi(body);
    if (v < kMinFullRefreshEvery) {
      v = kMinFullRefreshEvery;
    }
    if (v > kMaxFullRefreshEvery) {
      v = kMaxFullRefreshEvery;
    }
    settingsSetFullRefreshEvery((uint8_t)v);
    mqttPublishState();
  }
}

static bool connectMqtt() {
  Settings s = settingsGet();
  if (!s.mqtt_enabled || s.mqtt_host[0] == '\0' || !wifiIsConnected()) {
    return false;
  }
  IPAddress mqtt_ip;
  if (netResolvePreferIpv4(s.mqtt_host, mqtt_ip)) {
    g_mqtt.setServer(mqtt_ip, s.mqtt_port);
  } else {
    Serial.printf("MQTT DNS failed for '%s'\n", s.mqtt_host);
    appStateSetMqtt(false);
    return false;
  }
  g_mqtt.setCallback(onMqttMessage);
  g_mqtt.setBufferSize(1024);
  g_mqtt.setKeepAlive(30);

  bool ok;
  if (s.mqtt_user[0]) {
    ok = g_mqtt.connect(kMqttClientId, s.mqtt_user, s.mqtt_password);
  } else {
    ok = g_mqtt.connect(kMqttClientId);
  }
  if (!ok) {
    Serial.printf("MQTT connect failed, rc=%d\n", g_mqtt.state());
    appStateSetMqtt(false);
    return false;
  }

  char topic[80];
  snprintf(topic, sizeof(topic), "%s/cmd/#", kMqttBaseTopic);
  g_mqtt.subscribe(topic);
  g_discovery_sent = false;
  publishDiscovery();
  mqttPublishState();
  appStateSetMqtt(true);
  Serial.println("MQTT connected, HA discovery published");
  return true;
}

void mqttBegin() {
  g_mqtt.setBufferSize(1024);
}

void mqttReload() {
  if (g_mqtt.connected()) {
    g_mqtt.disconnect();
  }
  appStateSetMqtt(false);
  g_last_attempt = 0;
}

void mqttLoop() {
  Settings s = settingsGet();
  if (!s.mqtt_enabled || !wifiIsConnected()) {
    if (g_mqtt.connected()) {
      g_mqtt.disconnect();
    }
    appStateSetMqtt(false);
    return;
  }

  if (!g_mqtt.connected()) {
    appStateSetMqtt(false);
    if (millis() - g_last_attempt > 5000) {
      g_last_attempt = millis();
      connectMqtt();
    }
    return;
  }

  g_mqtt.loop();
  if (!g_discovery_sent) {
    publishDiscovery();
  }
  if (millis() - g_last_publish >= kMqttPublishMs) {
    g_last_publish = millis();
    mqttPublishState();
  }
}

bool mqttIsConnected() { return g_mqtt.connected(); }
