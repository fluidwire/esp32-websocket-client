/*
 * ESP32 WebSocket Client
 * ----------------------
 * Opens a persistent WebSocket connection to a server and streams sensor
 * data as JSON frames every few seconds. Auto-reconnects if the link drops.
 * This is the live-dashboard counterpart to MQTT: one always-on socket the
 * browser can read in real time.
 *
 * The demo reads the ESP32's internal hall sensor and temperature so it runs
 * with no extra hardware. Swap readSensors() for your real sensor.
 *
 * Required libraries (install via Library Manager):
 *   - "WebSockets" by Markus Sattler   (library name: arduinoWebSockets, links2004)
 *   - "ArduinoJson" by Benoit Blanchon
 *
 * Board: any ESP32 dev board (ESP32 core for Arduino installed via Boards Mgr)
 *
 * Setup:
 *   1. Copy config.h.example to config.h
 *   2. Edit config.h with your WiFi creds + WebSocket server host/port/path
 *   3. Flash. Open Serial Monitor at 115200.
 *
 * Quick test server (Node.js):
 *   npm i ws  &&  node -e "const {WebSocketServer}=require('ws'); \
 *     new WebSocketServer({port:8080}).on('connection',s=> \
 *     s.on('message',m=>console.log(''+m)));"
 * Then set WS_HOST to your PC's LAN IP, WS_PORT 8080, WS_PATH "/".
 *
 * (c) 2026 Fluidwire. Released under the MIT License.
 * https://github.com/fluidwire
 */

#include <WiFi.h>
#include <WebSocketsClient.h>   // links2004/arduinoWebSockets
#include <ArduinoJson.h>
#include "config.h"

const uint32_t SEND_INTERVAL_MS = 3000;

WebSocketsClient webSocket;
uint32_t lastSend = 0;
bool wsConnected = false;

void onWsEvent(WStype_t type, uint8_t *payload, size_t length) {
  switch (type) {
    case WStype_CONNECTED:
      wsConnected = true;
      Serial.printf("WS: connected to %s:%u%s\n", WS_HOST, WS_PORT, WS_PATH);
      break;
    case WStype_DISCONNECTED:
      wsConnected = false;
      Serial.println("WS: disconnected");
      break;
    case WStype_TEXT:
      Serial.printf("WS: server said: %.*s\n", (int)length, payload);
      break;
    default:
      break;   // ignore binary/ping/pong for this demo
  }
}

void connectWiFi() {
  Serial.printf("WiFi: connecting to %s ", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.printf(" OK, ip=%s\n", WiFi.localIP().toString().c_str());
}

void readSensors(float &tempC, int &hall) {
  // Built-in sensors so the demo needs no wiring. Replace with your own.
  tempC = temperatureRead();   // ESP32 internal temp (rough, deg C)
  hall  = hallRead();          // ESP32 internal hall sensor
}

void setup() {
  Serial.begin(115200);
  delay(200);
  connectWiFi();

  webSocket.begin(WS_HOST, WS_PORT, WS_PATH);
  webSocket.onEvent(onWsEvent);
  webSocket.setReconnectInterval(5000);   // auto-retry every 5 s if dropped
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) connectWiFi();
  webSocket.loop();

  uint32_t now = millis();
  if (now - lastSend < SEND_INTERVAL_MS) return;
  lastSend = now;

  if (!wsConnected) return;   // socket not up yet; skip this tick

  float tempC; int hall;
  readSensors(tempC, hall);

  JsonDocument doc;            // ArduinoJson 7 style
  doc["device"]   = WS_CLIENT_ID;
  doc["temp_c"]   = round(tempC * 10) / 10.0;
  doc["hall"]     = hall;
  doc["uptime_s"] = now / 1000;

  char frame[160];
  size_t n = serializeJson(doc, frame, sizeof(frame));
  webSocket.sendTXT(frame, n);
  Serial.printf("WS send -> %s\n", frame);
}
