#include "app_state.h"

#include <string.h>

static AppState g_state;
static SemaphoreHandle_t g_mutex = nullptr;

void appStateInit() {
  g_mutex = xSemaphoreCreateMutex();
  g_state.boot_ms = millis();
  g_state.page = DisplayPage::Boot;
}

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

AppState appStateSnapshot() {
  lock();
  AppState copy = g_state;
  unlock();
  return copy;
}

void appStateSetReadings(const SensorReadings &r) {
  lock();
  g_state.readings = r;
  unlock();
}

void appStateSetPage(DisplayPage page) {
  lock();
  g_state.page = page;
  unlock();
}

void appStateSetOta(bool active) {
  lock();
  g_state.ota_in_progress = active;
  unlock();
}

void appStateSetInfoPage(bool active) {
  lock();
  g_state.info_page_active = active;
  unlock();
}

void appStateSetWifi(bool connected, const char *ip, const char *ssid, int8_t rssi) {
  lock();
  g_state.wifi_connected = connected;
  g_state.rssi = rssi;
  if (ip) {
    strncpy(g_state.ip, ip, sizeof(g_state.ip) - 1);
    g_state.ip[sizeof(g_state.ip) - 1] = '\0';
  }
  if (ssid) {
    strncpy(g_state.ssid, ssid, sizeof(g_state.ssid) - 1);
    g_state.ssid[sizeof(g_state.ssid) - 1] = '\0';
  }
  unlock();
}

void appStateSetMqtt(bool connected) {
  lock();
  g_state.mqtt_connected = connected;
  unlock();
}

void appStateSetTimeSynced(bool synced) {
  lock();
  g_state.time_synced = synced;
  unlock();
}

void appStateSetMac(const char *mac) {
  lock();
  if (mac) {
    strncpy(g_state.mac, mac, sizeof(g_state.mac) - 1);
    g_state.mac[sizeof(g_state.mac) - 1] = '\0';
  }
  unlock();
}

void appStateRequestFullRefresh() {
  lock();
  g_state.force_full_refresh = true;
  unlock();
}

bool appStateTakeFullRefresh() {
  lock();
  bool v = g_state.force_full_refresh;
  g_state.force_full_refresh = false;
  unlock();
  return v;
}

SemaphoreHandle_t appStateMutex() { return g_mutex; }
