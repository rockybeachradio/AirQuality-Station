#pragma once

#include <Arduino.h>

// -----------------------------------------------------------------------------
// Firmware identity
// -----------------------------------------------------------------------------
#ifndef FW_VERSION
#define FW_VERSION "2.0.0-beta.1"
#endif
#ifndef FIRMWARE_VERSION
#define FIRMWARE_VERSION FW_VERSION
#endif

static constexpr const char *kFirmwareName = "AirQuality Station";
static constexpr const char *kFirmwareVersion = FIRMWARE_VERSION;
static constexpr const char *kHostname = "airquality-station";
static constexpr const char *kMdnsName = "airquality-station";
static constexpr const char *kFriendlyName = "AirQuality Station";

// -----------------------------------------------------------------------------
// Verified pinout (ESP32-C6 DevKitC-1) — matches airquality-station.yaml on main
// -----------------------------------------------------------------------------
static constexpr int kPinI2cSda = 6;
static constexpr int kPinI2cScl = 7;
static constexpr uint8_t kSen55Address = 0x69;

static constexpr int kPinEpdClk = 18;
static constexpr int kPinEpdMosi = 19;
static constexpr int kPinEpdCs = 5;
static constexpr int kPinEpdDc = 16;
static constexpr int kPinEpdReset = 4;
static constexpr int kPinEpdBusy = 10;
static constexpr bool kEpdBusyInverted = false;  // YAML: busy_pin inverted: False

// Touch button: GPIO3, active HIGH, 500 ms delayed-on debounce (YAML filters)
static constexpr int kPinTouch = 3;
static constexpr bool kTouchActiveHigh = true;
static constexpr uint32_t kTouchDebounceMs = 500;

// -----------------------------------------------------------------------------
// Timing
// -----------------------------------------------------------------------------
static constexpr uint32_t kSensorIntervalMs = 15000;     // SEN55 poll (v1: 15s)
static constexpr uint32_t kDisplayIntervalMs = 60000;    // partial refresh every 60s
static constexpr uint32_t kInfoPageDurationMs = 15000;   // device-info page
static constexpr uint32_t kHistorySampleMs = 60000;      // 1 sample / minute
static constexpr uint32_t kHistoryFlushMs = 20UL * 60UL * 1000UL;  // 20 minutes
static constexpr uint32_t kMqttPublishMs = 15000;
static constexpr uint32_t kWebhookIntervalMs = 60000;
static constexpr uint32_t kWifiConnectTimeoutMs = 20000;
static constexpr uint32_t kWifiRetryMs = 30000;
static constexpr uint32_t kWatchdogTimeoutMs = 30000;
static constexpr uint32_t kNtpSyncWaitMs = 8000;

// -----------------------------------------------------------------------------
// History ring buffer: 24 h at 1-minute resolution
// -----------------------------------------------------------------------------
static constexpr uint16_t kHistoryCapacity = 1440;
static constexpr const char *kHistoryPath = "/history.bin";
static constexpr uint32_t kHistoryMagic = 0x41514831;  // 'AQH1'
static constexpr uint16_t kHistoryVersion = 1;

// -----------------------------------------------------------------------------
// Display
// -----------------------------------------------------------------------------
static constexpr uint16_t kDisplayWidth = 400;
static constexpr uint16_t kDisplayHeight = 300;
static constexpr uint8_t kDefaultFullRefreshEvery = 30;
static constexpr uint8_t kMinFullRefreshEvery = 1;
static constexpr uint8_t kMaxFullRefreshEvery = 120;
static constexpr uint32_t kEpdSpiHz = 4000000;

// -----------------------------------------------------------------------------
// SEN55 compensation (v1 YAML: temperature_compensation.offset = -2.0)
// ESPHome: T_compensated = T + (slope * T) + offset
// -----------------------------------------------------------------------------
static constexpr float kSen55HwTempOffsetC = -2.0f;
static constexpr float kDefaultTempOffsetC = 0.0f;
static constexpr float kMinTempOffsetC = -10.0f;
static constexpr float kMaxTempOffsetC = 10.0f;

// -----------------------------------------------------------------------------
// Network defaults (no real credentials)
// -----------------------------------------------------------------------------
static constexpr const char *kApSsid = "AirQuality-Station";
static constexpr const char *kNtpServer1 = "0.pool.ntp.org";
static constexpr const char *kNtpServer2 = "1.pool.ntp.org";
static constexpr const char *kNtpServer3 = "2.pool.ntp.org";
static constexpr const char *kTimezone = "CET-1CEST,M3.5.0,M10.5.0/3";  // Europe/Berlin

static constexpr uint16_t kHttpPort = 80;
static constexpr uint16_t kDefaultMqttPort = 1883;
static constexpr const char *kMqttClientId = "airquality-station";
static constexpr const char *kMqttBaseTopic = "airquality-station";
static constexpr const char *kHaDiscoveryPrefix = "homeassistant";

// -----------------------------------------------------------------------------
// NVS
// -----------------------------------------------------------------------------
static constexpr const char *kNvsNamespace = "aqs";

// -----------------------------------------------------------------------------
// Task / stack sizes
// -----------------------------------------------------------------------------
static constexpr uint32_t kDisplayTaskStack = 8192;
static constexpr UBaseType_t kDisplayTaskPriority = 1;

// -----------------------------------------------------------------------------
// Buffer sizes (fixed, no heap churn in loops)
// -----------------------------------------------------------------------------
static constexpr size_t kJsonStatusBytes = 1536;
static constexpr size_t kLineBufBytes = 192;
static constexpr size_t kSsidMax = 32;
static constexpr size_t kPassMax = 64;
static constexpr size_t kHostMax = 64;
static constexpr size_t kUrlMax = 192;
static constexpr size_t kUserMax = 32;
static constexpr size_t kMqttPassMax = 64;
