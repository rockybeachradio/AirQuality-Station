#pragma once

#include <math.h>

// Magnus dew point (°C). Returns NAN when T/RH are invalid or RH <= 0.1 %.
float climateDewPointC(float temp_c, float rh);

// Absolute humidity (g/m³) from temperature (°C) and relative humidity (%).
float climateAbsHumidity(float temp_c, float rh);
