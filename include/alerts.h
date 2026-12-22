#pragma once

#include "app_state.h"
#include "settings.h"

struct AlertFlags {
  bool any = false;
  bool temp = false;
  bool humidity = false;
  bool voc = false;
  bool nox = false;
  bool pm1 = false;
  bool pm25 = false;
  bool pm4 = false;
  bool pm10 = false;
};

void alertsUpdate(const SensorReadings &r, const Settings &cfg);
AlertFlags alertsSnapshot();
AlertFlags infoAlertsSnapshot();
const char *alertsOverallStatus();
