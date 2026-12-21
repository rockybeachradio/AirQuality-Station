#pragma once

void mqttBegin();
void mqttLoop();
void mqttPublishState();
bool mqttIsConnected();
void mqttReload();
