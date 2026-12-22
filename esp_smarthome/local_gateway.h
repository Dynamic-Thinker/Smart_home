#ifndef LOCAL_GATEWAY_H
#define LOCAL_GATEWAY_H

#include <Arduino.h>
#include <ESPAsyncWebServer.h>

void registerGatewayRoutes(AsyncWebServer &server);
void gatewayLoop();

#endif
