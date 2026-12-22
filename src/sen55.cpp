#include "sen55.h"

#include <SensirionI2CSen5x.h>
#include <Wire.h>
#include <math.h>

#include "config.h"

static SensirionI2CSen5x g_sen5x;
static bool g_ready = false;

static void logError(const char *what, uint16_t error) {
  char msg[64];
  errorToString(error, msg, sizeof(msg));
  Serial.printf("SEN55 %s failed: %s\n", what, msg);
}

bool sen55Begin() {
  Wire.begin(kPinI2cSda, kPinI2cScl);
  Wire.setClock(100000);
  g_sen5x.begin(Wire);

  uint16_t error = g_sen5x.deviceReset();
  if (error) {
    logError("reset", error);
    g_ready = false;
    return false;
  }
  delay(100);

  // Match v1 YAML: acceleration_mode low, HW temperature offset -2.0 °C
  error = g_sen5x.setRhtAccelerationMode(0);
  if (error) {
    logError("rht accel", error);
  }

  error = g_sen5x.setTemperatureOffsetSimple(kSen55HwTempOffsetC);
  if (error) {
    logError("temp offset", error);
  }

  error = g_sen5x.startMeasurement();
  if (error) {
    logError("start", error);
    g_ready = false;
    return false;
  }

  g_ready = true;
  Serial.println("SEN55 measurement started");
  return true;
}

bool sen55ApplyFanAutoClean(bool enabled) {
  uint32_t interval = enabled ? kFanCleanIntervalS : 0;
  uint16_t error = g_sen5x.setFanAutoCleaningInterval(interval);
  if (error) {
    logError("fan auto-clean interval", error);
    return false;
  }
  Serial.printf("SEN55 fan auto-clean %s (interval %lu s)\n", enabled ? "on" : "off",
                (unsigned long)interval);
  return true;
}

bool sen55Ready() { return g_ready; }

bool sen55StartFanCleaning() {
  if (!g_ready) {
    return false;
  }
  uint16_t error = g_sen5x.startFanCleaning();
  if (error) {
    logError("fan clean", error);
    return false;
  }
  Serial.println("SEN55 fan cleaning started");
  return true;
}

bool sen55Read(SensorReadings &out, float software_offset_c) {
  if (!g_ready) {
    return false;
  }

  bool data_ready = false;
  uint16_t error = g_sen5x.readDataReady(data_ready);
  if (error) {
    logError("data ready", error);
    return false;
  }
  if (!data_ready) {
    return false;
  }

  float pm1, pm25, pm4, pm10, rh, temp, voc, nox;
  error = g_sen5x.readMeasuredValues(pm1, pm25, pm4, pm10, rh, temp, voc, nox);
  if (error) {
    logError("read", error);
    return false;
  }

  out.pm1 = pm1;
  out.pm25 = pm25;
  out.pm4 = pm4;
  out.pm10 = pm10;
  out.humidity = rh;
  out.temperature = isnan(temp) ? NAN : (temp + software_offset_c);
  out.voc = voc;
  out.nox = nox;
  out.valid = true;
  out.updated_ms = millis();
  return true;
}
