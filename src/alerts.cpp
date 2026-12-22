#include "alerts.h"

#include <math.h>

static AlertFlags g_alerts;
static AlertFlags g_info_alerts;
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

static void setAny(AlertFlags &flags) {
  flags.any = flags.temp || flags.humidity || flags.voc || flags.nox || flags.pm1 || flags.pm25 ||
              flags.pm4 || flags.pm10;
}

// E-paper, MQTT, and Homey alerts stay Warn-based (temp_min/max, voc_max, ...).
// Info thresholds are tracked separately as info_alerts for WebUI / overall_status.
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
  setAny(g_alerts);

  g_info_alerts.temp = updateRangeAlert(g_info_alerts.temp, r.temperature, cfg.temp_info_min,
                                        cfg.temp_info_max, cfg.hysteresis_pct);
  g_info_alerts.humidity =
      updateRangeAlert(g_info_alerts.humidity, r.humidity, cfg.humidity_info_min,
                       cfg.humidity_info_max, cfg.hysteresis_pct);
  g_info_alerts.voc = updateMaxAlert(g_info_alerts.voc, r.voc, cfg.voc_info_max, cfg.hysteresis_pct);
  g_info_alerts.nox = updateMaxAlert(g_info_alerts.nox, r.nox, cfg.nox_info_max, cfg.hysteresis_pct);
  g_info_alerts.pm1 = updateMaxAlert(g_info_alerts.pm1, r.pm1, cfg.pm1_info_max, cfg.hysteresis_pct);
  g_info_alerts.pm25 =
      updateMaxAlert(g_info_alerts.pm25, r.pm25, cfg.pm25_info_max, cfg.hysteresis_pct);
  g_info_alerts.pm4 = updateMaxAlert(g_info_alerts.pm4, r.pm4, cfg.pm4_info_max, cfg.hysteresis_pct);
  g_info_alerts.pm10 =
      updateMaxAlert(g_info_alerts.pm10, r.pm10, cfg.pm10_info_max, cfg.hysteresis_pct);
  setAny(g_info_alerts);
  xSemaphoreGive(g_mutex);
}

static AlertFlags snapshotFlags(const AlertFlags &src) {
  if (!g_mutex) {
    g_mutex = xSemaphoreCreateMutex();
  }
  xSemaphoreTake(g_mutex, portMAX_DELAY);
  AlertFlags copy = src;
  xSemaphoreGive(g_mutex);
  return copy;
}

AlertFlags alertsSnapshot() { return snapshotFlags(g_alerts); }

AlertFlags infoAlertsSnapshot() { return snapshotFlags(g_info_alerts); }

const char *alertsOverallStatus() {
  AlertFlags warn = alertsSnapshot();
  if (warn.any) {
    return "warn";
  }
  AlertFlags info = infoAlertsSnapshot();
  if (info.any) {
    return "info";
  }
  return "ok";
}
