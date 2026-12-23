#include "local_gateway.h"

#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>
#include <ArduinoJson.h>

#include "config.h"
#include "webserver.h"

struct LocalDeviceTarget
{
    const char *id;
    const char *name;
    const char *host;
    uint16_t port;
    const char *username;
    const char *password;
};

// Extensible registry of local LAN devices managed via Room ESP gateway.
static const LocalDeviceTarget LOCAL_DEVICES[] = {
    {
        "portico",
        "Portico",
        PORTICO_HOST,
        PORTICO_PORT,
        PORTICO_HTTP_USER,
        PORTICO_HTTP_PASSWORD,
    },
};

static const size_t LOCAL_DEVICE_COUNT = sizeof(LOCAL_DEVICES) / sizeof(LOCAL_DEVICES[0]);

struct PendingGatewayJob
{
    bool active;
    AsyncWebServerRequest *request;
    const LocalDeviceTarget *target;
    String method;
    String path;
    String body;
};

static PendingGatewayJob pendingJob = {false, nullptr, nullptr, "", "", ""};

static const LocalDeviceTarget *findTarget(const String &deviceId)
{
    for (size_t i = 0; i < LOCAL_DEVICE_COUNT; ++i)
    {
        if (deviceId == LOCAL_DEVICES[i].id)
            return &LOCAL_DEVICES[i];
    }
    return nullptr;
}

static bool enqueueGatewayJob(
    AsyncWebServerRequest *request,
    const LocalDeviceTarget *target,
    const String &method,
    const String &path,
    const String &body)
{
    if (pendingJob.active)
    {
        request->send(503, "application/json", "{\"success\":false,\"error\":\"Gateway busy, retry shortly\"}");
        return false;
    }

    pendingJob.active = true;
    pendingJob.request = request;
    pendingJob.target = target;
    pendingJob.method = method;
    pendingJob.path = path;
    pendingJob.body = body;

    request->onDisconnect([]() {
        pendingJob.request = nullptr;
    });

    return true;
}

static void handleDevicesList(AsyncWebServerRequest *request)
{
    StaticJsonDocument<512> doc;
    doc["gateway"] = DEVICE_ID;
    JsonArray devices = doc.createNestedArray("devices");

    JsonObject self = devices.createNestedObject();
    self["id"] = DEVICE_ID;
    self["name"] = "Ashraq's Room";
    self["type"] = "local_host";

    for (size_t i = 0; i < LOCAL_DEVICE_COUNT; ++i)
    {
        JsonObject item = devices.createNestedObject();
        item["id"] = LOCAL_DEVICES[i].id;
        item["name"] = LOCAL_DEVICES[i].name;
        item["host"] = LOCAL_DEVICES[i].host;
        item["type"] = "lan_proxy";
    }

    String out;
    serializeJson(doc, out);
    request->send(200, "application/json", out);
}

static void handleDeviceStatus(AsyncWebServerRequest *request, const String &deviceId)
{
    const LocalDeviceTarget *target = findTarget(deviceId);
    if (!target)
    {
        request->send(404, "application/json", "{\"success\":false,\"error\":\"Unknown local device\"}");
        return;
    }
    enqueueGatewayJob(request, target, "GET", "/api/v1/status", "");
}

static void handlePorticoRelay(AsyncWebServerRequest *request)
{
    const LocalDeviceTarget *target = findTarget("portico");
    if (!target)
    {
        request->send(404, "application/json", "{\"success\":false,\"error\":\"Portico target not configured\"}");
        return;
    }

    int relay = 0;
    bool hasState = false;
    bool desiredState = false;

    if (request->hasParam("relay", true) && request->hasParam("state", true))
    {
        relay = request->getParam("relay", true)->value().toInt();
        const String stateStr = request->getParam("state", true)->value();
        if (stateStr == "true" || stateStr == "1")
        {
            hasState = true;
            desiredState = true;
        }
        else if (stateStr == "false" || stateStr == "0")
        {
            hasState = true;
            desiredState = false;
        }
    }

    if (relay < 1 || relay > 4 || !hasState)
    {
        request->send(400, "application/json", "{\"success\":false,\"error\":\"Expected relay (1..4) and state (true|false)\"}");
        return;
    }

    String path = String("/api/v1/relay/") + String(relay);
    String body = desiredState ? "{\"state\":true}" : "{\"state\":false}";
    enqueueGatewayJob(request, target, "PUT", path, body);
}

void registerGatewayRoutes(AsyncWebServer &server)
{
    server.on("/api/devices", HTTP_GET, handleDevicesList);

    server.on("/api/devices/portico/status", HTTP_GET, [](AsyncWebServerRequest *request) {
        handleDeviceStatus(request, "portico");
    });

    server.on("/api/devices/portico/relay", HTTP_POST, handlePorticoRelay);

    server.on("/api/devices/portico/relay", HTTP_OPTIONS, [](AsyncWebServerRequest *request) {
        AsyncWebServerResponse *response = request->beginResponse(204);
        response->addHeader("Access-Control-Allow-Methods", "GET, POST, PUT, OPTIONS");
        response->addHeader("Access-Control-Allow-Headers", "Content-Type");
        request->send(response);
    });
}

void gatewayLoop()
{
    if (!pendingJob.active)
        return;

    AsyncWebServerRequest *req = pendingJob.request;
    const LocalDeviceTarget *target = pendingJob.target;
    const String method = pendingJob.method;
    const String path = pendingJob.path;
    const String body = pendingJob.body;

    pendingJob.active = false;
    pendingJob.request = nullptr;
    pendingJob.target = nullptr;
    pendingJob.method = "";
    pendingJob.path = "";
    pendingJob.body = "";

    if (!req || !target)
        return;

    if (WiFi.status() != WL_CONNECTED)
    {
        req->send(503, "application/json", "{\"success\":false,\"error\":\"Room ESP Wi-Fi disconnected\"}");
        return;
    }

    WiFiClient client;
    HTTPClient http;
    http.setReuse(false);
    http.setTimeout(4000);

    const String url = String("http://") + target->host + ":" + String(target->port) + path;
    if (!http.begin(client, url))
    {
        req->send(502, "application/json", "{\"success\":false,\"error\":\"Could not connect to downstream device\"}");
        return;
    }

    if (target->username && strlen(target->username) > 0)
    {
        http.setAuthorization(target->username, target->password);
    }

    int statusCode = -1;
    if (method == "GET")
    {
        statusCode = http.GET();
    }
    else if (method == "PUT")
    {
        http.addHeader("Content-Type", "application/json");
        statusCode = http.PUT(body);
    }
    else if (method == "POST")
    {
        http.addHeader("Content-Type", "application/json");
        statusCode = http.POST(body);
    }

    String responseBody = statusCode > 0 ? http.getString() : "";
    http.end();

    if (!req)
        return;

    if (statusCode <= 0)
    {
        req->send(502, "application/json", "{\"success\":false,\"error\":\"Downstream device unreachable on LAN\"}");
        return;
    }

    if (responseBody.length() == 0)
    {
        responseBody = "{\"success\":true}";
    }

    if (statusCode >= 200 && statusCode < 300 && method == "GET" && path == "/api/v1/status")
    {
        events.send(responseBody.c_str(), "portico_state", millis());
    }

    req->send(statusCode, "application/json", responseBody);
}
