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
  uint32_t last_check_unix;
  char last_check[24];
};

void otaUpdaterBegin();
void otaRequestCheck();
bool otaRequestInstall();
OtaStatus otaStatusSnapshot();
bool otaUpdateAvailable();
