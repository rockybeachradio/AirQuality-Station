#pragma once

#include <Arduino.h>

enum class WifiTestState : uint8_t {
  Idle = 0,
  Connecting,
  Connected,
  Failed,
};

void wifiBegin();
void wifiLoop();
bool wifiIsConnected();
bool wifiIsApMode();
void wifiStartNtp();
bool wifiTimeSynced();
void wifiFormatTime(char *buf, size_t len, const char *fmt);
uint32_t wifiUnixTime();
int8_t wifiRssi();
void wifiIp(char *buf, size_t len);
void wifiStaIp(char *buf, size_t len);
void wifiSsid(char *buf, size_t len);
void wifiMac(char *buf, size_t len);
void wifiApplyNewCredentials();
void wifiForgetAndStartAp();
void wifiPortalResetCredentials();
void wifiApplyHostname();
void wifiMdnsHostname(char *buf, size_t len);
void wifiApplyNetworkConfig();
WifiTestState wifiTestState();
const char *wifiTestStateName();
void wifiTestIp(char *buf, size_t len);
const char *wifiTestReason();
int wifiScanJson(char *buf, size_t len);
const char *wifiScanCache();
bool wifiScanBusy();
void wifiScanRequestRescan();
int wifiScanStatusJson(char *buf, size_t len);
