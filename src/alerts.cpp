#include "alerts.h"

#include <math.h>

static AlertFlags g_alerts;
static SemaphoreHandle_t g_mutex = nullptr;

static float bandFor(float threshold, float hysteresis_pct) {
  float mag = fabsf(threshold);
  if (mag < 1.0f) {
    mag = 1.0f;
  }
  return mag * hysteresis_pct / 100.0f;
}

static bool updateMaxAlert(bool currently, float value, float max_v, float hysteresis_pct) {
  if (isnan(value)) {
    return currently;
  }
  float band = bandFor(max_v, hysteresis_pct);
  if (currently) {
    return value > (max_v - band);
  }
  return value > max_v;
}

static bool updateRangeAlert(bool currently, float value, float min_v, float max_v,
                             float hysteresis_pct) {
  if (isnan(value)) {
    return currently;
  }
  float band_min = bandFor(min_v, hysteresis_pct);
  float band_max = bandFor(max_v, hysteresis_pct);
  if (currently) {
    return value < (min_v + band_min) || value > (max_v - band_max);
  }
  return value < min_v || value > max_v;
}

// E-paper, MQTT, and Homey alerts stay Warn-based (temp_min/max, voc_max, ...).
// Info thresholds are WebUI-only and do not change the existing alerts booleans.
void alertsUpdate(const SensorReadings &r, const Settings &cfg) {
  if (!g_mutex) {
    g_mutex = xSemaphoreCreateMutex();
  }
  if (!r.valid) {
    return;
  }
  xSemaphoreTake(g_mutex, portMAX_DELAY);
  g_alerts.temp = updateRangeAlert(g_alerts.temp, r.temperature, cfg.temp_min, cfg.temp_max,
                                   cfg.hysteresis_pct);
  g_alerts.humidity = updateRangeAlert(g_alerts.humidity, r.humidity, cfg.humidity_min,
                                       cfg.humidity_max, cfg.hysteresis_pct);
  g_alerts.voc = updateMaxAlert(g_alerts.voc, r.voc, cfg.voc_max, cfg.hysteresis_pct);
  g_alerts.nox = updateMaxAlert(g_alerts.nox, r.nox, cfg.nox_max, cfg.hysteresis_pct);
  g_alerts.pm1 = updateMaxAlert(g_alerts.pm1, r.pm1, cfg.pm1_max, cfg.hysteresis_pct);
  g_alerts.pm25 = updateMaxAlert(g_alerts.pm25, r.pm25, cfg.pm25_max, cfg.hysteresis_pct);
  g_alerts.pm4 = updateMaxAlert(g_alerts.pm4, r.pm4, cfg.pm4_max, cfg.hysteresis_pct);
  g_alerts.pm10 = updateMaxAlert(g_alerts.pm10, r.pm10, cfg.pm10_max, cfg.hysteresis_pct);
  g_alerts.any = g_alerts.temp || g_alerts.humidity || g_alerts.voc || g_alerts.nox || g_alerts.pm1 ||
                 g_alerts.pm25 || g_alerts.pm4 || g_alerts.pm10;
  xSemaphoreGive(g_mutex);
}

AlertFlags alertsSnapshot() {
  if (!g_mutex) {
    g_mutex = xSemaphoreCreateMutex();
  }
  xSemaphoreTake(g_mutex, portMAX_DELAY);
  AlertFlags copy = g_alerts;
  xSemaphoreGive(g_mutex);
  return copy;
}
