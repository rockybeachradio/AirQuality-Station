#pragma once

#include <Arduino.h>

int touchRawLevel();
bool touchIsPressed();
bool touchIsArmed();
uint32_t touchPressCount();
uint32_t touchLastPressMs();
void touchLatchPress();
bool touchTriggerShortPress();
