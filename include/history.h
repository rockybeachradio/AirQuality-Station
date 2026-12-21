#pragma once

#include <Arduino.h>

#include "app_state.h"
#include "config.h"

struct HistorySample {
  uint32_t ts;
  int16_t pm1_x10;
  int16_t pm25_x10;
  int16_t pm4_x10;
  int16_t pm10_x10;
  int16_t rh_x10;
  int16_t temp_x10;
  int16_t voc;
  int16_t nox;
};

bool historyBegin();
void historyAdd(const SensorReadings &r, uint32_t unix_ts);
void historyFlush();
uint16_t historyCount();
bool historyGet(uint16_t chronological_index, HistorySample &out);
void historyCopySeries(uint8_t channel, float *dst, uint16_t max_n, uint16_t &out_n);
// channel: 0 pm1, 1 pm25, 2 pm4, 3 pm10, 4 humidity, 5 temperature, 6 voc, 7 nox
