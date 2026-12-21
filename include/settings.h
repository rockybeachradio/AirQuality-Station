#pragma once

#include <Arduino.h>

#include "config.h"

struct Settings {
  char wifi_ssid[kSsidMax + 1];
  char wifi_password[kPassMax + 1];
  bool mqtt_enabled;
  char mqtt_host[kHostMax + 1];
  uint16_t mqtt_port;
  char mqtt_user[kUserMax + 1];
  char mqtt_password[kMqttPassMax + 1];
  bool webhook_enabled;
  char webhook_url[kUrlMax + 1];
  float temp_offset_c;
  uint8_t full_refresh_every;
};

void settingsInit();
Settings settingsGet();
void settingsSave(const Settings &s);
bool settingsHasWifi();
void settingsSetTempOffset(float offset);
void settingsSetFullRefreshEvery(uint8_t every);
float settingsTempOffset();
uint8_t settingsFullRefreshEvery();
