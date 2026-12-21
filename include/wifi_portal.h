#pragma once

#include <Arduino.h>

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
void wifiSsid(char *buf, size_t len);
void wifiMac(char *buf, size_t len);
void wifiApplyNewCredentials();
