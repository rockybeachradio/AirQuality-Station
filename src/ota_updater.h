#pragma once

#include <Arduino.h>

struct OtaStatus {
  char current_version[16];
  char latest_version[24];
  char download_url[256];
  char error[160];
  bool update_available;
  bool checking;
  bool updating;
  uint8_t progress;
};

void otaUpdaterBegin();
void otaRequestCheck();
bool otaRequestInstall();
OtaStatus otaStatusSnapshot();
bool otaUpdateAvailable();
