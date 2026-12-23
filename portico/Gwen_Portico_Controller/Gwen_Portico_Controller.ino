/*
 * Gwen Portico Controller v1.1
 * ESP8266 ESP-01 + STM8S003F3 four-channel relay board.
 *
 * UART directions:
 *   STM8 TX -> ESP RX (GPIO3): ASCII AT boot commands (if this board revision
 *                              sends them), then no relay-state feedback.
 *   ESP TX  -> STM8 RX (GPIO1): "OK\r\n" for each AT line, then 4-byte relay
 *                              command frames.
 *
 * Relay frame: A0 <channel> <state> <checksum>
 * checksum = (0xA0 + channel + state) & 0xFF
 *
 * IMPORTANT: configure STM8_UART_BAUD for the exact PCB revision. 9600 is the
 * default supplied by the user, but some clones may use 115200. No STM8 relay
 * acknowledgement or physical-state feedback is assumed.
 */

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <WiFiClientSecureBearSSL.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <EEPROM.h>
#include <time.h>
#include <string.h>
#include "config.h"

ESP8266WebServer server(80);
BearSSL::WiFiClientSecure mqttTlsClient;
PubSubClient mqttClient(mqttTlsClient);
BearSSL::X509List *mqttTrustAnchor = nullptr;

static const uint32_t EEPROM_MAGIC = 0x4757454EUL; // GWEN
static const uint8_t EEPROM_VERSION = 1;
static const size_t EEPROM_BYTES = 32;

struct PersistedState {
  uint32_t magic;
  uint8_t version;
  uint8_t relayMask;
  uint8_t checksum;
  uint8_t reserved;
};

uint8_t relayMask = 0; // bit 0..3 correspond to relay 1..4
bool eepromStateValid = false;
bool mqttTlsReady = false;
bool ntpStarted = false;
bool clockReady = false;

uint32_t lastWifiAttempt = 0;
uint32_t lastMqttAttempt = 0;
String lastCommandId;
String mqttCommandTopic, mqttStateTopic, mqttAvailabilityTopic, mqttAckTopic;

// STM8 -> ESP boot-line parser. It only replies to ASCII lines beginning AT.
char uartLine[96];
size_t uartLineLength = 0;

const char *relayNames[4] = {
  "gate_light", "tube_light_1", "tube_light_2", "bulb"
};

uint8_t persistedChecksum(const PersistedState &s) {
  uint8_t c = 0x5A;
  c ^= (uint8_t)(s.magic & 0xFF);
  c ^= (uint8_t)((s.magic >> 8) & 0xFF);
  c ^= (uint8_t)((s.magic >> 16) & 0xFF);
  c ^= (uint8_t)((s.magic >> 24) & 0xFF);
  c ^= s.version;
  c ^= s.relayMask;
  c ^= s.reserved;
  return c;
}

bool relayIsOn(uint8_t relay) {
  return relay >= 1 && relay <= 4 && (relayMask & (1U << (relay - 1))) != 0;
}

bool saveRelayMask(uint8_t newMask) {
  PersistedState s;
  s.magic = EEPROM_MAGIC;
  s.version = EEPROM_VERSION;
  s.relayMask = newMask & 0x0F;
  s.reserved = 0;
  s.checksum = persistedChecksum(s);
  EEPROM.put(0, s);
  if (!EEPROM.commit()) return false;
  eepromStateValid = true;
  return true;
}

void loadRelayMask() {
  PersistedState s;
  EEPROM.get(0, s);
  const bool valid = s.magic == EEPROM_MAGIC &&
                     s.version == EEPROM_VERSION &&
                     (s.relayMask & 0xF0) == 0 &&
                     s.checksum == persistedChecksum(s);
  if (valid) {
    relayMask = s.relayMask;
    eepromStateValid = true;
  } else {
    relayMask = 0; // first boot/corrupt record: default all OFF
    eepromStateValid = saveRelayMask(relayMask);
  }
}

void serviceStm8Uart() {
  while (Serial.available() > 0) {
    const char ch = (char)Serial.read();
    if (ch == '\r' || ch == '\n') {
      if (uartLineLength > 0) {
        uartLine[uartLineLength] = '\0';
        // Accept only an AT-prefixed line; ignore all other bytes/text.
        if (uartLineLength >= 2 && uartLine[0] == 'A' && uartLine[1] == 'T') {
          // The STM8 expects the response from the original ESP AT firmware.
          Serial.write((const uint8_t *)"OK\r\n", 4);
          Serial.flush();
        }
        uartLineLength = 0;
      }
    } else if (uartLineLength < sizeof(uartLine) - 1) {
      // Preserve printable ASCII only. Binary/noisy bytes are not AT commands.
      if (ch >= 0x20 && ch <= 0x7E) uartLine[uartLineLength++] = ch;
      else uartLineLength = 0;
    } else {
      uartLineLength = 0; // discard an overlong line
    }
  }
}

void sendRelayPacket(uint8_t relay, bool on) {
  if (relay < 1 || relay > 4) return;
  const uint8_t stateByte = on ? 0x01 : 0x00;
  const uint8_t frame[4] = {
    0xA0, relay, stateByte,
    (uint8_t)((0xA0 + relay + stateByte) & 0xFF)
  };
  Serial.write(frame, sizeof(frame));
  Serial.flush();
}

void restoreRelaysFromEeprom() {
  // Replay persisted desired states after the STM8's initial AT exchange.
  for (uint8_t relay = 1; relay <= 4; ++relay) {
    sendRelayPacket(relay, relayIsOn(relay));
    delay(120);
  }
}

String makeStateJson() {
  StaticJsonDocument<384> doc;
  doc["deviceId"] = DEVICE_ID;
  doc["wifiConnected"] = WiFi.status() == WL_CONNECTED;
  doc["ip"] = WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : "";
  doc["mqttConnected"] = mqttClient.connected();
  doc["eepromValid"] = eepromStateValid;
  doc["stateSource"] = "persisted_commanded_state";
  doc["hardwareFeedbackAvailable"] = false;
  JsonObject relays = doc.createNestedObject("relays");
  for (uint8_t i = 1; i <= 4; ++i) {
    char key[2] = {(char)('0' + i), '\0'};
    JsonObject item = relays.createNestedObject(key);
    item["name"] = relayNames[i - 1];
    item["state"] = relayIsOn(i);
  }
  String output;
  serializeJson(doc, output);
  return output;
}

void publishState() {
  if (!mqttClient.connected()) return;
  const String payload = makeStateJson();
  mqttClient.publish(mqttStateTopic.c_str(), payload.c_str(), true);
}

void publishAck(const String &commandId, bool accepted, uint8_t relay) {
  if (!mqttClient.connected()) return;
  StaticJsonDocument<192> doc;
  doc["commandId"] = commandId;
  doc["accepted"] = accepted;
  doc["relay"] = relay;
  doc["state"] = relayIsOn(relay);
  doc["hardwareFeedbackAvailable"] = false;
  String payload;
  serializeJson(doc, payload);
  mqttClient.publish(mqttAckTopic.c_str(), payload.c_str(), false);
}

// EEPROM is updated BEFORE the UART command. If commit fails, no relay command
// is sent and the previous in-memory state is restored.
bool setRelayState(uint8_t relay, bool desired) {
  if (relay < 1 || relay > 4) return false;
  const uint8_t oldMask = relayMask;
  const uint8_t bit = (uint8_t)(1U << (relay - 1));
  const uint8_t newMask = desired ? (uint8_t)(oldMask | bit)
                                  : (uint8_t)(oldMask & (uint8_t)~bit);
  if (newMask != oldMask) {
    relayMask = newMask;
    if (!saveRelayMask(newMask)) {
      relayMask = oldMask;
      return false;
    }
    sendRelayPacket(relay, desired);
    publishState();
  }
  // Same-state SET is intentionally a no-op: safe for retries/duplicate QoS 1.
  return true;
}

bool setAllRelays(const bool desired[4]) {
  uint8_t newMask = 0;
  for (uint8_t i = 0; i < 4; ++i) if (desired[i]) newMask |= (1U << i);
  const uint8_t oldMask = relayMask;
  if (newMask == oldMask) return true;
  relayMask = newMask;
  if (!saveRelayMask(newMask)) {
    relayMask = oldMask;
    return false;
  }
  for (uint8_t relay = 1; relay <= 4; ++relay) {
    const bool oldState = (oldMask & (1U << (relay - 1))) != 0;
    const bool newState = (newMask & (1U << (relay - 1))) != 0;
    if (oldState != newState) {
      sendRelayPacket(relay, newState);
      delay(35);
    }
  }
  publishState();
  return true;
}

bool authenticateRequest() {
  if (server.authenticate(HTTP_API_USER, HTTP_API_PASSWORD)) return true;
  server.requestAuthentication(BASIC_AUTH, "Gwen Portico", "Authentication required");
  return false;
}

void sendJson(int status, const String &body) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(status, "application/json", body);
}

void sendError(int status, const char *message) {
  StaticJsonDocument<160> doc;
  doc["success"] = false;
  doc["error"] = message;
  String body;
  serializeJson(doc, body);
  sendJson(status, body);
}

void handleHealth() {
  if (!authenticateRequest()) return;
  StaticJsonDocument<256> doc;
  doc["success"] = true;
  doc["deviceId"] = DEVICE_ID;
  doc["wifiConnected"] = WiFi.status() == WL_CONNECTED;
  doc["ip"] = WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : "";
  doc["mqttConnected"] = mqttClient.connected();
  doc["eepromValid"] = eepromStateValid;
  String body;
  serializeJson(doc, body);
  sendJson(200, body);
}

void handleStatus() {
  if (!authenticateRequest()) return;
  sendJson(200, makeStateJson());
}

void handleSingleRelay(uint8_t relay) {
  if (!authenticateRequest()) return;
  if (!server.hasArg("plain")) return sendError(400, "JSON body required");
  StaticJsonDocument<160> doc;
  if (deserializeJson(doc, server.arg("plain"))) return sendError(400, "Invalid JSON");
  if (!doc["state"].is<bool>()) return sendError(400, "state must be boolean");
  const bool desired = doc["state"].as<bool>();
  if (!setRelayState(relay, desired)) return sendError(500, "EEPROM commit failed; relay command not sent");
  StaticJsonDocument<256> response;
  response["success"] = true;
  response["deviceId"] = DEVICE_ID;
  response["relay"] = relay;
  response["name"] = relayNames[relay - 1];
  response["state"] = relayIsOn(relay);
  response["stateSource"] = "persisted_commanded_state";
  response["hardwareFeedbackAvailable"] = false;
  String body;
  serializeJson(response, body);
  sendJson(200, body);
}

void handleAllRelays() {
  if (!authenticateRequest()) return;
  if (!server.hasArg("plain")) return sendError(400, "JSON body required");
  StaticJsonDocument<256> doc;
  if (deserializeJson(doc, server.arg("plain")) || !doc["relays"].is<JsonObject>())
    return sendError(400, "Expected relays object with keys 1..4");
  JsonObject relays = doc["relays"].as<JsonObject>();
  bool desired[4];
  for (uint8_t i = 0; i < 4; ++i) {
    String key = String(i + 1);
    if (!relays[key].is<bool>()) return sendError(400, "Each relay value must be boolean");
    desired[i] = relays[key].as<bool>();
  }
  if (!setAllRelays(desired)) return sendError(500, "EEPROM commit failed; relay commands not sent");
  sendJson(200, makeStateJson());
}

void handleNotFound() { sendError(404, "Route not found"); }

void registerHttpRoutes() {
  server.on("/health", HTTP_GET, handleHealth);
  server.on("/api/v1/status", HTTP_GET, handleStatus);
  server.on("/api/v1/relay/1", HTTP_PUT, [](){ handleSingleRelay(1); });
  server.on("/api/v1/relay/2", HTTP_PUT, [](){ handleSingleRelay(2); });
  server.on("/api/v1/relay/3", HTTP_PUT, [](){ handleSingleRelay(3); });
  server.on("/api/v1/relay/4", HTTP_PUT, [](){ handleSingleRelay(4); });
  server.on("/api/v1/relays", HTTP_PUT, handleAllRelays);
  // Compatibility aliases for the future room gateway.
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/relay/1", HTTP_PUT, [](){ handleSingleRelay(1); });
  server.on("/api/relay/2", HTTP_PUT, [](){ handleSingleRelay(2); });
  server.on("/api/relay/3", HTTP_PUT, [](){ handleSingleRelay(3); });
  server.on("/api/relay/4", HTTP_PUT, [](){ handleSingleRelay(4); });
  server.onNotFound(handleNotFound);
  server.begin();
}

void mqttCallback(char *topic, byte *payload, unsigned int length) {
  if (mqttCommandTopic != String(topic) || length == 0 || length > 256) return;
  StaticJsonDocument<192> doc;
  if (deserializeJson(doc, payload, length)) return;
  const char *id = doc["commandId"] | "";
  String commandId(id);
  if (commandId.length() == 0 || commandId.length() > 64) return;

  if (strcmp(doc["action"] | "", "ping") == 0) {
    publishAck(commandId, true, 0);
    publishState();
    return;
  }

  const int relayValue = doc["relay"] | 0;
  if (!doc["state"].is<bool>() || relayValue < 1 || relayValue > 4) return;

  const uint8_t relay = (uint8_t)relayValue;
  bool accepted = true;
  if (commandId != lastCommandId) {
    accepted = setRelayState(relay, doc["state"].as<bool>());
    lastCommandId = commandId;
  }
  publishAck(commandId, accepted, relay);
  publishState();
}

void buildMqttTopics() {
  const String base = String(MQTT_TOPIC_PREFIX) + "/" + DEVICE_ID;
  mqttCommandTopic = base + "/command";
  mqttStateTopic = base + "/state";
  mqttAvailabilityTopic = base + "/availability";
  mqttAckTopic = base + "/ack";
}

bool beginMqttTls() {
  if (strstr(MQTT_ROOT_CA_PEM, "PASTE_THE_EMQX") != nullptr || strlen(MQTT_ROOT_CA_PEM) < 100)
    return false;
  if (mqttTrustAnchor) {
    delete mqttTrustAnchor;
    mqttTrustAnchor = nullptr;
  }
  mqttTrustAnchor = new BearSSL::X509List(MQTT_ROOT_CA_PEM);
  mqttTlsClient.setTrustAnchors(mqttTrustAnchor);
  mqttTlsClient.setBufferSizes(512, 512);
  mqttTlsClient.setTimeout(10);
  return mqttTrustAnchor != nullptr;
}

void startClockSync() {
  if (ntpStarted || WiFi.status() != WL_CONNECTED) return;
  configTime(0, 0, NTP_SERVER_1, NTP_SERVER_2);
  ntpStarted = true;
}

void updateClockStatus() {
  if (!clockReady && time(nullptr) > 1700000000) clockReady = true;
}

void startWifiStation() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA); // station only: join the configured router, no SoftAP
  WiFi.hostname(DEVICE_HOSTNAME);
  WiFi.setAutoReconnect(true);

  // Apply the configured static IPv4 address BEFORE connecting.
  if (!WiFi.config(STATIC_IP, GATEWAY_IP, SUBNET_MASK, DNS1_IP, DNS2_IP)) {
    // Do not silently fall back to DHCP if the static configuration fails.
    lastWifiAttempt = millis();
    return;
  }

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  lastWifiAttempt = millis();
}

void maintainWifi() {
  if (WiFi.status() == WL_CONNECTED) return;
  if (millis() - lastWifiAttempt < WIFI_RECONNECT_INTERVAL_MS) return;
  lastWifiAttempt = millis();
  WiFi.config(STATIC_IP, GATEWAY_IP, SUBNET_MASK, DNS1_IP, DNS2_IP);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

void connectMqttIfNeeded() {
  if (WiFi.status() != WL_CONNECTED || !clockReady || !mqttTlsReady || mqttClient.connected()) return;
  if (millis() - lastMqttAttempt < MQTT_RECONNECT_INTERVAL_MS) return;
  lastMqttAttempt = millis();

  // Serverless plan: clean/temporary session. No offline command queue is kept.
  // A fixed client ID still gives the device a stable identity; cleanSession=true
  // avoids persistent-session minutes and stale queued relay commands.
  const bool connected = mqttClient.connect(
    MQTT_CLIENT_ID, MQTT_USERNAME, MQTT_PASSWORD,
    mqttAvailabilityTopic.c_str(), 1, true, "offline", true
  );
  if (connected) {
    mqttClient.subscribe(mqttCommandTopic.c_str(), 1);
    mqttClient.publish(mqttAvailabilityTopic.c_str(), "online", true);
    publishState();
  }
}

void setup() {
  // Hardware UART is shared with STM8. NEVER print debug logs to Serial.
  Serial.begin(STM8_UART_BAUD, SERIAL_8N1);
  Serial.setDebugOutput(false);

  // The STM8 may transmit its first AT command before this sketch has started
  // listening (ESP8266 ROM boot happens first). A short OK burst helps release
  // a board revision waiting for the stock AT firmware response; subsequent
  // AT lines are answered individually by serviceStm8Uart().
  for (uint8_t i = 0; i < STM8_BOOT_OK_BURST_COUNT; ++i) {
    Serial.write((const uint8_t *)"OK\r\n", 4);
    Serial.flush();
    delay(STM8_BOOT_OK_BURST_GAP_MS);
  }

  EEPROM.begin(EEPROM_BYTES);
  loadRelayMask();
  buildMqttTopics();
  registerHttpRoutes();
  startWifiStation();

  // Give the STM8 time to issue its startup AT commands. Reply to each AT line.
  // This bounded wait avoids hanging forever on revisions that omit the handshake.
  const uint32_t bootStart = millis();
  while (millis() - bootStart < STM8_BOOT_HANDSHAKE_WINDOW_MS) {
    serviceStm8Uart();
    delay(1);
    yield();
  }
  restoreRelaysFromEeprom();

  mqttClient.setServer(MQTT_HOST, MQTT_PORT);
  mqttClient.setCallback(mqttCallback);
  mqttClient.setKeepAlive(MQTT_KEEPALIVE_SECONDS);
  mqttClient.setSocketTimeout(10);
  mqttClient.setBufferSize(512);
  mqttTlsReady = beginMqttTls();
}

void loop() {
  serviceStm8Uart();
  server.handleClient();
  maintainWifi();
  if (WiFi.status() == WL_CONNECTED) {
    startClockSync();
    updateClockStatus();
  }
  connectMqttIfNeeded();
  if (mqttClient.connected()) mqttClient.loop();
  yield();
}
