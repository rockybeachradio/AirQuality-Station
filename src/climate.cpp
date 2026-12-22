#include "climate.h"

#include <math.h>

static bool climateInputsOk(float temp_c, float rh) {
  return !isnan(temp_c) && !isnan(rh) && rh > 0.1f && rh <= 100.0f;
}

float climateDewPointC(float temp_c, float rh) {
  if (!climateInputsOk(temp_c, rh)) {
    return NAN;
  }
  const float gamma = (17.625f * temp_c) / (243.04f + temp_c) + logf(rh / 100.0f);
  const float denom = 17.625f - gamma;
  if (fabsf(denom) < 1e-6f) {
    return NAN;
  }
  return (243.04f * gamma) / denom;
}

float climateAbsHumidity(float temp_c, float rh) {
  if (!climateInputsOk(temp_c, rh) || (273.15f + temp_c) <= 0.0f) {
    return NAN;
  }
  const float es = 6.112f * expf((17.67f * temp_c) / (temp_c + 243.5f));
  return (es * rh * 2.1674f) / (273.15f + temp_c);
}
