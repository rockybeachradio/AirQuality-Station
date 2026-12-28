#pragma once

#include <Arduino.h>

struct SysInfo {
  float cpu_pct;
  float cpu_peak_pct;
  float heap_pct;
  float heap_peak_pct;
  uint32_t heap_used_kb;
  uint32_t heap_total_kb;
  uint32_t heap_free_kb;
  uint32_t heap_min_free_kb;
  float app_pct;
  float app_used_mb;
  float app_total_mb;
  float fs_pct;
  float fs_used_kb;
  float fs_total_kb;
};

void sysInfoBegin();
void sysInfoLoop();
SysInfo sysInfoSnapshot();
