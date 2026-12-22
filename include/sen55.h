#pragma once

#include "app_state.h"

bool sen55Begin();
bool sen55Read(SensorReadings &out, float software_offset_c);
bool sen55Ready();
bool sen55StartFanCleaning();
bool sen55ApplyFanAutoClean(bool enabled);
