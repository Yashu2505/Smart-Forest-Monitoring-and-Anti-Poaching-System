#include <SPI.h>
#include <LoRa.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP8266WiFi.h>
#include <WebSocketsServer.h>
#include <ArduinoJson.h>

// ── WiFi credentials ─────────────────────────────────────────────
const char* WIFI_SSID     = "rme";
const char* WIFI_PASSWORD = "jaganath";

// ── OLED ─────────────────────────────────────────────────────────
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT  64
#define OLED_RESET     -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ── Alert types ──────────────────────────────────────────────────
#define ALERT_NONE    0
#define ALERT_FIRE    1
#define ALERT_PERSON  2
#define ALERT_HOLD_MS 5000

// ── WebSocket server on port 81 ──────────────────────────────────
WebSocketsServer webSocket = WebSocketsServer(81);

// ── State ────────────────────────────────────────────────────────
String        latestData   = "";
String        latestSensor = "Waiting...";
int           alertType    = ALERT_NONE;
unsigned long alertSetAt   = 0;

float  lastTemp    = 0;
float  lastHum     = 0;
int    lastGas     = 0;
int    lastRSSI    = 0;
int    packetCount = 0;
bool   loraReady   = false;

// ── Forward declarations ─────────────────────────────────────────
void updateOLED();
void sendState(int clientNum);
void parseSensorString(const String& s);
bool initLoRa();

// ================================================================
//  WebSocket event handler
// ================================================================
void onWebSocketEvent(uint8_t clientNum, WStype_t type,
                      uint8_t* payload, size_t length) {
  switch (type) {
    case WStype_CONNECTED:
      Serial.printf("[WS] Client #%u connected\n", clientNum);
      sendState(clientNum);
      break;
    case WStype_DISCONNECTED:
      Serial.printf("[WS] Client #%u disconnected\n", clientNum);
      break;
    default:
      break;
  }
}

// ================================================================
//  Build and send JSON state
// ================================================================
void sendState(int clientNum) {
  StaticJsonDocument<256> doc;
  doc["type"]    = "data";
  doc["temp"]    = lastTemp;
  doc["hum"]     = lastHum;
  doc["gas"]     = lastGas;
  doc["rssi"]    = lastRSSI;
  doc["packets"] = packetCount;
  doc["alert"]   = alertType;
  doc["raw"]     = latestData;

  String json;
  serializeJson(doc, json);

  if (clientNum == -1) webSocket.broadcastTXT(json);
  else                 webSocket.sendTXT(clientNum, json);
}

// ================================================================
//  Parse "Temp:32.6 Hum:33.0 Gas:86" sensor string
// ================================================================
void parseSensorString(const String& s) {
  int ti = s.indexOf("Temp:");
  int hi = s.indexOf("Hum:");
  int gi = s.indexOf("Gas:");
  if (ti >= 0) lastTemp = s.substring(ti + 5).toFloat();
  if (hi >= 0) lastHum  = s.substring(hi + 4).toFloat();
  if (gi >= 0) lastGas  = s.substring(gi + 4).toInt();
}

// ================================================================
//  OLED update
// ================================================================
void updateOLED() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  if (alertType == ALERT_FIRE) {
    display.setTextSize(2);
    display.setCursor(0,  0); display.println("* FIRE *");
    display.println("* ALERT! *");
    display.setTextSize(1);
    display.setCursor(0, 48);
    String detail = latestData;
    int idx = detail.indexOf("FIRE ALERT:");
    if (idx >= 0) detail = detail.substring(idx + 11);
    detail.trim();
    display.println(detail.substring(0, 21));

  } else if (alertType == ALERT_PERSON) {
    display.setTextSize(1);
    display.setCursor(0,  0); display.println("* ALERT *");
    display.setCursor(0, 16); display.println("Person/Vehicle");
    display.setCursor(0, 30); display.println("DETECTED!");
    display.setCursor(0, 48); display.println("Check area now!");

  } else {
    display.setTextSize(1);
    display.setCursor(0,  0); display.println("IoT LoRa Receiver");
    display.drawLine(0, 11, 127, 11, SSD1306_WHITE);
    display.setCursor(0, 16); display.println(latestSensor.substring(0, 21));
    if (latestSensor.length() > 21) {
      display.setCursor(0, 28);
      display.println(latestSensor.substring(21));
    }
    display.setCursor(0, 48);
    display.println(WiFi.localIP().toString());
  }

  display.display();
}

// ================================================================
//  Init LoRa
// ================================================================
bool initLoRa() {
  // Hard reset
  pinMode(16, OUTPUT);
  digitalWrite(16, LOW);  delay(20);
  digitalWrite(16, HIGH); delay(20);

  LoRa.setPins(15, 16, 4);   // NSS=D8, RST=D0, DIO0=D2

  if (!LoRa.begin(868E6)) return false;

  // ── Must match transmitter exactly ──
  LoRa.setSyncWord(0x12);
  LoRa.setSpreadingFactor(7);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(5);

  return true;
}

// ================================================================
//  setup
// ================================================================
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== ESP8266 LoRa Receiver + WebSocket ===");

  // ── OLED first ────────────────────────────────────────────────
  Wire.begin(0, 5);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("[ERROR] OLED init failed!");
    for (;;);
  }
  Serial.println("[OK] OLED");

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0,  0); display.println("IoT LoRa Receiver");
  display.setCursor(0, 16); display.println("Connecting WiFi...");
  display.display();

  // ── WiFi first — fully settle before LoRa ────────────────────
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("[..] WiFi connecting");

  unsigned long wifiStart = millis();
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    yield();
    Serial.print(".");
    if (millis() - wifiStart > 15000) {
      Serial.println("\n[WARN] WiFi timeout — continuing without WiFi");
      break;
    }
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();
    Serial.println("[OK] WiFi — IP: " + WiFi.localIP().toString());
    display.clearDisplay();
    display.setCursor(0,  0); display.println("WiFi Connected!");
    display.setCursor(0, 16); display.println(WiFi.localIP().toString());
    display.setCursor(0, 32); display.println("Starting LoRa...");
    display.display();
  } else {
    display.clearDisplay();
    display.setCursor(0,  0); display.println("WiFi FAILED");
    display.setCursor(0, 16); display.println("Starting LoRa...");
    display.display();
  }

  // ── Wait for WiFi RF to settle before LoRa SPI ───────────────
  delay(1000);

  // ── LoRa after WiFi ───────────────────────────────────────────
  if (initLoRa()) {
    loraReady = true;
    Serial.println("[OK] LoRa — 868 MHz");
    Serial.println("[OK] SyncWord=0x12 SF=7 BW=125kHz");
  } else {
    Serial.println("[ERROR] LoRa init failed! Check wiring:");
    Serial.println("  NSS=D8  RST=D0  DIO0=D2");
    Serial.println("  MOSI=D7 MISO=D6 SCK=D5");
    display.clearDisplay();
    display.setCursor(0,  0); display.println("LoRa FAILED!");
    display.setCursor(0, 16); display.println("Check wiring:");
    display.setCursor(0, 28); display.println("NSS=D8 RST=D0");
    display.setCursor(0, 40); display.println("DIO0=D2");
    display.display();
  }

  // ── WebSocket ─────────────────────────────────────────────────
  if (WiFi.status() == WL_CONNECTED) {
    webSocket.begin();
    webSocket.onEvent(onWebSocketEvent);
    Serial.println("[OK] WebSocket on port 81");
  }

  // ── Final OLED ────────────────────────────────────────────────
  delay(300);
  display.clearDisplay();
  display.setCursor(0,  0); display.println("IoT LoRa Receiver");
  display.drawLine(0, 11, 127, 11, SSD1306_WHITE);
  display.setCursor(0, 16); display.println(loraReady ? "LoRa : OK" : "LoRa : FAILED");
  display.setCursor(0, 28); display.println(
    WiFi.status() == WL_CONNECTED
      ? "IP:" + WiFi.localIP().toString()
      : "WiFi: No connection"
  );
  display.setCursor(0, 48); display.println("Waiting for data...");
  display.display();

  Serial.println("=== Receiver Ready ===\n");
}

// ================================================================
//  loop
// ================================================================
void loop() {

  if (WiFi.status() == WL_CONNECTED) {
    webSocket.loop();
  }

  if (!loraReady) {
    delay(100);
    return;
  }

  // ── Heartbeat every 5s ────────────────────────────────────────
  static unsigned long lastHeartbeat = 0;
  if (millis() - lastHeartbeat > 5000) {
    lastHeartbeat = millis();
    Serial.printf("[HEARTBEAT] Listening... packets=%d\n", packetCount);
  }

  // ── Check for LoRa packet ─────────────────────────────────────
  int packetSize = LoRa.parsePacket();

  if (packetSize) {
    String received = "";
    while (LoRa.available()) received += (char)LoRa.read();
    received.trim();
    latestData = received;
    lastRSSI   = LoRa.packetRssi();
    packetCount++;

    Serial.println("========================================");
    Serial.println("RECEIVED : " + received);
    Serial.println("RSSI     : " + String(lastRSSI) + " dBm");

    if (received.indexOf("FIRE ALERT") >= 0) {

      alertType  = ALERT_FIRE;
      alertSetAt = millis();
      Serial.println("STATUS   : * FIRE ALERT *");
      updateOLED();
      sendState(-1);

    } else if (received.indexOf("Person/Vehicle") >= 0) {

      alertType  = ALERT_PERSON;
      alertSetAt = millis();
      Serial.println("STATUS   : * PERSON/VEHICLE ALERT *");
      updateOLED();
      sendState(-1);

    } else {
      latestSensor = received;
      parseSensorString(received);
      Serial.println("STATUS   : Normal");

      bool alertExpired = (millis() - alertSetAt) > ALERT_HOLD_MS;
      if (alertType == ALERT_NONE || alertExpired) {
        alertType = ALERT_NONE;
        updateOLED();
      } else {
        Serial.println("OLED     : Alert hold active");
      }
      sendState(-1);
    }

    Serial.println("========================================\n");
  }
}