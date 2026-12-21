#pragma once

#include "app_state.h"

bool epaperBegin();
void epaperStartTask();
void epaperRequest(DisplayPage page, bool full_refresh);
void epaperPauseForOta();
void epaperResumeAfterOtaFailure();
bool epaperBusy();
