#include "webhook.h"

#include <HTTPClient.h>
#include <WiFi.h>
#include <stdio.h>

#include "app_state.h"
#include "config.h"
#include "settings.h"
#include "wifi_portal.h"

static uint32_t g_last_push = 0;

void webhookReload() { g_last_push = 0; }

void webhookLoop() {
  Settings s = settingsGet();
  if (!s.webhook_enabled || s.webhook_url[0] == '\0' || !wifiIsConnected()) {
    return;
  }
  uint32_t interval_ms = (uint32_t)s.webhook_interval_s * 1000UL;
  if (interval_ms < (uint32_t)kMinWebhookIntervalS * 1000UL) {
    interval_ms = kWebhookIntervalMs;
  }
  if (millis() - g_last_push < interval_ms) {
    return;
  }
  g_last_push = millis();

  AppState st = appStateSnapshot();
  char payload[kJsonStatusBytes];
  snprintf(payload, sizeof(payload),
           "{\"device\":\"%s\",\"firmware\":\"%s\",\"pm1\":%.1f,\"pm25\":%.1f,\"pm4\":%.1f,"
           "\"pm10\":%.1f,\"humidity\":%.1f,\"temperature\":%.1f,\"voc\":%.0f,\"nox\":%.0f,"
           "\"rssi\":%d,\"uptime\":%lu}",
           kHostname, kFirmwareVersion, st.readings.pm1, st.readings.pm25, st.readings.pm4,
           st.readings.pm10, st.readings.humidity, st.readings.temperature, st.readings.voc,
           st.readings.nox, (int)st.rssi, (unsigned long)((millis() - st.boot_ms) / 1000));

  HTTPClient http;
  http.setTimeout(4000);
  if (!http.begin(s.webhook_url)) {
    Serial.println("Webhook begin failed");
    return;
  }
  http.addHeader("Content-Type", "application/json");
  int code = http.POST((uint8_t *)payload, strlen(payload));
  Serial.printf("Webhook POST -> %d\n", code);
  http.end();
}
