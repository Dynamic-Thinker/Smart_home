#pragma once

// Copy config.example.h to config.h and enter your own values.
// NEVER commit config.h or real credentials.

// Wi-Fi: ESP8266 station mode
#define WIFI_SSID       "YOUR_WIFI_SSID"
#define WIFI_PASSWORD   "YOUR_WIFI_PASSWORD"
#define DEVICE_HOSTNAME "gwenhome"

// Static IPv4 configuration
#define STATIC_IP       IPAddress(192, 168, 1, 50)
#define GATEWAY_IP      IPAddress(192, 168, 1, 1)
#define SUBNET_MASK     IPAddress(255, 255, 255, 0)
#define DNS1_IP         IPAddress(8, 8, 8, 8)
#define DNS2_IP         IPAddress(1, 1, 1, 1)

#define DEVICE_ID "room"

// Allowed origin for browser Local Network Access requests (use "*" for testing or your Netlify URL)
#define ALLOWED_CORS_ORIGIN "https://YOUR-SITE.netlify.app"

// EMQX Cloud Serverless deployment credentials
#define MQTT_HOST         "YOUR_EMQX_BROKER_HOST"
#define MQTT_PORT         8883
#define MQTT_USERNAME     "YOUR_MQTT_USERNAME"
#define MQTT_PASSWORD     "YOUR_MQTT_PASSWORD"
#define MQTT_CLIENT_ID    "gwen-room-esp01"
#define MQTT_TOPIC_PREFIX "gwen/devices"

// Paste the complete CA PEM downloaded for your EMQX deployment
static const char MQTT_ROOT_CA_PEM[] PROGMEM = R"EOF(
PASTE_THE_EMQX_ROOT_CA_PEM_HERE
)EOF";

#define NTP_SERVER_1 "pool.ntp.org"
#define NTP_SERVER_2 "time.google.com"

#define WIFI_RECONNECT_INTERVAL_MS 15000UL
#define MQTT_RECONNECT_INTERVAL_MS 15000UL
#define MQTT_KEEPALIVE_SECONDS     120

// Local LAN downstream devices (Room ESP acts as local gateway)
#define PORTICO_HOST          "192.168.1.51"
#define PORTICO_PORT          80
#define PORTICO_HTTP_USER     "gwen-local"
#define PORTICO_HTTP_PASSWORD "YOUR_PORTICO_HTTP_PASSWORD"
