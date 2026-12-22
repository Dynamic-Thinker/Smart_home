#pragma once

// Copy config.example.h to config.h and enter your own values.
// NEVER commit real credentials or private CA material.

// Wi-Fi: ESP8266 station mode (joins your router; does not create an AP).
#define WIFI_SSID       "YOUR_WIFI_SSID"
#define WIFI_PASSWORD   "YOUR_WIFI_PASSWORD"
#define DEVICE_HOSTNAME "gwen-portico"

// Static IPv4 configuration.
#define STATIC_IP       IPAddress(192, 168, 1, 51)
#define GATEWAY_IP      IPAddress(192, 168, 1, 1)
#define SUBNET_MASK     IPAddress(255, 255, 255, 0)
#define DNS1_IP         IPAddress(8, 8, 8, 8)
#define DNS2_IP         IPAddress(1, 1, 1, 1)

#define DEVICE_ID "portico"

// STM8 UART
#define STM8_UART_BAUD 115200
#define STM8_BOOT_HANDSHAKE_WINDOW_MS 5000UL
#define STM8_BOOT_OK_BURST_COUNT 3
#define STM8_BOOT_OK_BURST_GAP_MS 100

// Local LAN API Basic Auth. HTTP is not encrypted; do not port-forward it.
#define HTTP_API_USER     "gwen-local"
#define HTTP_API_PASSWORD "YOUR_HTTP_API_PASSWORD"

// EMQX Cloud Serverless deployment credentials.
#define MQTT_HOST         "YOUR_EMQX_BROKER_HOST"
#define MQTT_PORT         8883
#define MQTT_USERNAME     "YOUR_MQTT_USERNAME"
#define MQTT_PASSWORD     "YOUR_MQTT_PASSWORD"
#define MQTT_CLIENT_ID    "gwen-portico-esp01"
#define MQTT_TOPIC_PREFIX "gwen/devices"

// Paste the complete CA PEM downloaded for your EMQX deployment.
// Do not use setInsecure().
static const char MQTT_ROOT_CA_PEM[] PROGMEM = R"EOF(
PASTE_THE_EMQX_ROOT_CA_PEM_HERE
)EOF";

#define NTP_SERVER_1 "pool.ntp.org"
#define NTP_SERVER_2 "time.google.com"

#define WIFI_RECONNECT_INTERVAL_MS 15000UL
#define MQTT_RECONNECT_INTERVAL_MS 15000UL
#define MQTT_KEEPALIVE_SECONDS 120
