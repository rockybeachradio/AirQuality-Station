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
  uint16_t webhook_interval_s;
  float temp_offset_c;
  uint8_t full_refresh_every;
  float temp_min;
  float temp_max;
  float humidity_min;
  float humidity_max;
  float voc_max;
  float nox_max;
  float pm1_max;
  float pm25_max;
  float pm4_max;
  float pm10_max;
  float temp_info_min;
  float temp_info_max;
  float humidity_info_min;
  float humidity_info_max;
  float voc_info_max;
  float nox_info_max;
  float pm1_info_max;
  float pm25_info_max;
  float pm4_info_max;
  float pm10_info_max;
  float hysteresis_pct;
  bool fan_auto_clean;
  bool use_dhcp;
  char static_ip[kIpStrMax + 1];
  char gateway[kIpStrMax + 1];
  char subnet[kIpStrMax + 1];
  char dns[kIpStrMax + 1];
  char web_user[kUserMax + 1];
  char web_password[kPassMax + 1];
  char ui_lang[4];
  char temp_unit[2];
  char device_name[kDeviceNameMax + 1];
  char web_url[kWebUrlMax + 1];
  char ipv6_mode[8];
  char ipv6_addr[kIpv6StrMax + 1];
  uint8_t ipv6_prefix;
  char ipv6_gw[kIpv6StrMax + 1];
  char ipv6_dns[kIpv6StrMax + 1];
};

void settingsInit();
Settings settingsGet();
void settingsSave(const Settings &s);
bool settingsHasWifi();
void settingsSetTempOffset(float offset);
void settingsSetFullRefreshEvery(uint8_t every);
float settingsTempOffset();
uint8_t settingsFullRefreshEvery();
bool settingsWebAuthEnabled();
void settingsClearWifi();
void settingsResetAll();
void settingsMdnsHostname(char *buf, size_t len);
