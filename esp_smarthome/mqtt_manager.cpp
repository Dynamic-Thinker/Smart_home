#include "mqtt_manager.h"

#include <ESP8266WiFi.h>
#include <WiFiClientSecureBearSSL.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <time.h>
#include <string.h>

#include "config.h"
#include "serial_manager.h"
#include "state_manager.h"
#include "webserver.h"

static BearSSL::WiFiClientSecure mqttTlsClient;
static PubSubClient mqttClient(mqttTlsClient);
static BearSSL::X509List *mqttTrustAnchor = nullptr;

static bool mqttTlsReady = false;
static bool ntpStarted = false;
static bool clockReady = false;
static uint32_t lastMqttAttempt = 0;
static String lastCommandId;

static String mqttCommandTopic;
static String mqttStateTopic;
static String mqttAvailabilityTopic;
static String mqttAckTopic;

static String porticoStateTopic;
static String porticoAvailabilityTopic;
static String porticoAckTopic;

static void buildMqttTopics()
{
    const String base = String(MQTT_TOPIC_PREFIX) + "/" + DEVICE_ID;
    mqttCommandTopic = base + "/command";
    mqttStateTopic = base + "/state";
    mqttAvailabilityTopic = base + "/availability";
    mqttAckTopic = base + "/ack";

    const String porticoBase = String(MQTT_TOPIC_PREFIX) + "/portico";
    porticoStateTopic = porticoBase + "/state";
    porticoAvailabilityTopic = porticoBase + "/availability";
    porticoAckTopic = porticoBase + "/ack";
}

static bool beginMqttTls()
{
    if (strstr(MQTT_ROOT_CA_PEM, "PASTE_THE_EMQX") != nullptr || strlen(MQTT_ROOT_CA_PEM) < 100)
        return false;

    if (mqttTrustAnchor)
    {
        delete mqttTrustAnchor;
        mqttTrustAnchor = nullptr;
    }

    mqttTrustAnchor = new BearSSL::X509List(MQTT_ROOT_CA_PEM);
    mqttTlsClient.setTrustAnchors(mqttTrustAnchor);
    mqttTlsClient.setBufferSizes(512, 512);
    mqttTlsClient.setTimeout(10);
    return mqttTrustAnchor != nullptr;
}

static String makeRoomMqttStateJson()
{
    const DashboardState &s = getDashboardState();
    StaticJsonDocument<384> doc;
    doc["deviceId"] = DEVICE_ID;
    doc["wifiConnected"] = WiFi.status() == WL_CONNECTED;
    doc["ip"] = WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : "";
    doc["mqttConnected"] = mqttClient.connected();
    doc["connected"] = s.connected;
    doc["main"] = s.mainPower;
    doc["tube"] = s.tube;
    doc["plug"] = s.plug;
    doc["fan"] = s.fan;
    doc["speed"] = s.speed;
    doc["cooler"] = s.cooler;

    String output;
    serializeJson(doc, output);
    return output;
}

static void publishAck(const String &commandId, bool accepted, const char *target, JsonVariantConst value)
{
    if (!mqttClient.connected())
        return;

    StaticJsonDocument<256> doc;
    doc["commandId"] = commandId;
    doc["accepted"] = accepted;
    doc["target"] = target;
    doc["value"] = value;

    String payload;
    serializeJson(doc, payload);
    mqttClient.publish(mqttAckTopic.c_str(), payload.c_str(), false);
}

static bool applyRoomCommand(const char *target, JsonVariantConst value)
{
    const HomeState &cur = getCurrentState();

    if (strcmp(target, "main") == 0)
    {
        if (value.is<bool>())
        {
            if (cur.mainPower != value.as<bool>())
                toggleMainPower();
        }
        else
        {
            toggleMainPower();
        }
        return true;
    }

    if (strcmp(target, "tube") == 0)
    {
        if (value.is<bool>())
        {
            if (cur.tube != value.as<bool>())
                toggleTube();
        }
        else
        {
            toggleTube();
        }
        return true;
    }

    if (strcmp(target, "plug") == 0)
    {
        if (value.is<bool>())
        {
            if (cur.plug != value.as<bool>())
                togglePlug();
        }
        else
        {
            togglePlug();
        }
        return true;
    }

    if (strcmp(target, "fan") == 0)
    {
        if (value.is<bool>())
        {
            if (cur.fan != value.as<bool>())
                toggleFan();
        }
        else
        {
            toggleFan();
        }
        return true;
    }

    if (strcmp(target, "speed") == 0)
    {
        if (!value.is<int>())
            return false;
        int v = value.as<int>();
        if (v < 0) v = 0;
        if (v > 100) v = 100;
        setFanSpeed((uint8_t)v);
        return true;
    }

    if (strcmp(target, "cooler") == 0)
    {
        if (!value.is<int>())
            return false;
        int v = value.as<int>();
        if (v < 0 || v > 2)
            return false;
        setCoolerState((uint8_t)v);
        return true;
    }

    return false;
}

static void mqttCallback(char *topic, byte *payload, unsigned int length)
{
    if (length == 0 || length > 512)
        return;

    const String topicStr(topic);

    if (topicStr == porticoStateTopic)
    {
        String json;
        json.reserve(length + 1);
        for (unsigned int i = 0; i < length; ++i)
            json += (char)payload[i];
        events.send(json.c_str(), "portico_state", millis());
        return;
    }

    if (topicStr == porticoAvailabilityTopic)
    {
        String avail;
        avail.reserve(length + 1);
        for (unsigned int i = 0; i < length; ++i)
            avail += (char)payload[i];
        avail.trim();
        avail.toLowerCase();
        const char *msg = (avail == "online") ? "{\"online\":true}" : "{\"online\":false}";
        events.send(msg, "portico_availability", millis());
        return;
    }

    if (topicStr == porticoAckTopic)
    {
        String ackJson;
        ackJson.reserve(length + 1);
        for (unsigned int i = 0; i < length; ++i)
            ackJson += (char)payload[i];
        events.send(ackJson.c_str(), "portico_ack", millis());
        return;
    }

    if (mqttCommandTopic != topicStr || length > 256)
        return;

    StaticJsonDocument<256> doc;
    if (deserializeJson(doc, payload, length))
        return;

    const char *id = doc["commandId"] | "";
    String commandId(id);
    if (commandId.length() == 0 || commandId.length() > 64)
        return;

    if (strcmp(doc["action"] | "", "ping") == 0)
    {
        publishAck(commandId, true, "ping", doc["action"]);
        publishRoomState();
        return;
    }

    const char *target = doc["target"] | "";
    if (strlen(target) == 0)
        return;

    JsonVariantConst value = doc["value"];
    bool accepted = true;

    if (commandId != lastCommandId)
    {
        accepted = applyRoomCommand(target, value);
        if (accepted)
        {
            updateStateFromArduino();
            clearStateFlag();
        }
        lastCommandId = commandId;
    }

    publishAck(commandId, accepted, target, value);
    publishRoomState();
}

void initializeMqtt()
{
    buildMqttTopics();
    mqttClient.setServer(MQTT_HOST, MQTT_PORT);
    mqttClient.setCallback(mqttCallback);
    mqttClient.setKeepAlive(MQTT_KEEPALIVE_SECONDS);
    mqttClient.setSocketTimeout(10);
    mqttClient.setBufferSize(512);
    mqttTlsReady = beginMqttTls();
}

void publishRoomState()
{
    if (!mqttClient.connected())
        return;
    const String payload = makeRoomMqttStateJson();
    mqttClient.publish(mqttStateTopic.c_str(), payload.c_str(), true);
}

bool isMqttConnected()
{
    return mqttClient.connected();
}

void mqttLoop()
{
    if (WiFi.status() != WL_CONNECTED)
        return;

    if (!ntpStarted)
    {
        configTime(0, 0, NTP_SERVER_1, NTP_SERVER_2);
        ntpStarted = true;
    }

    if (!clockReady && time(nullptr) > 1700000000)
        clockReady = true;

    if (!clockReady || !mqttTlsReady)
        return;

    if (!mqttClient.connected())
    {
        if (millis() - lastMqttAttempt < MQTT_RECONNECT_INTERVAL_MS)
            return;
        lastMqttAttempt = millis();

        const bool connected = mqttClient.connect(
            MQTT_CLIENT_ID,
            MQTT_USERNAME,
            MQTT_PASSWORD,
            mqttAvailabilityTopic.c_str(),
            1,
            true,
            "offline",
            true
        );

        if (connected)
        {
            mqttClient.subscribe(mqttCommandTopic.c_str(), 1);
            mqttClient.subscribe(porticoStateTopic.c_str(), 1);
            mqttClient.subscribe(porticoAvailabilityTopic.c_str(), 1);
            mqttClient.subscribe(porticoAckTopic.c_str(), 1);
            mqttClient.publish(mqttAvailabilityTopic.c_str(), "online", true);
            publishRoomState();
        }
        return;
    }

    mqttClient.loop();
}
