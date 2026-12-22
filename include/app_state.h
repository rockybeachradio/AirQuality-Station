#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include "config.h"

struct SensorReadings {
  float pm1 = NAN;
  float pm25 = NAN;
  float pm4 = NAN;
  float pm10 = NAN;
  float humidity = NAN;
  float temperature = NAN;  // after HW compensation + software offset
  float voc = NAN;
  float nox = NAN;
  bool valid = false;
  uint32_t updated_ms = 0;
};

enum class DisplayPage : uint8_t {
  Boot = 0,
  Dashboard,
  DeviceInfo,
  Ota,
  OtaFailed,
  Reboot,
  WifiReset,
};

struct AppState {
  SensorReadings readings;
  DisplayPage page = DisplayPage::Boot;
  bool ota_in_progress = false;
  bool info_page_active = false;
  bool wifi_connected = false;
  bool mqtt_connected = false;
  bool time_synced = false;
  bool force_full_refresh = false;
  uint32_t boot_ms = 0;
  int8_t rssi = 0;
  char ip[16] = "0.0.0.0";
  char ssid[kSsidMax + 1] = "";
  char mac[18] = "";
};

void appStateInit();
AppState appStateSnapshot();
void appStateSetReadings(const SensorReadings &r);
void appStateSetPage(DisplayPage page);
void appStateSetOta(bool active);
void appStateSetInfoPage(bool active);
void appStateSetWifi(bool connected, const char *ip, const char *ssid, int8_t rssi);
void appStateSetMqtt(bool connected);
void appStateSetTimeSynced(bool synced);
void appStateSetMac(const char *mac);
void appStateRequestFullRefresh();
bool appStateTakeFullRefresh();
SemaphoreHandle_t appStateMutex();
