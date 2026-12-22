#ifndef MQTT_MANAGER_H
#define MQTT_MANAGER_H

#include <Arduino.h>

void initializeMqtt();
void mqttLoop();
bool isMqttConnected();
void publishRoomState();

#endif
