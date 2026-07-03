#include <SPI.h>
#include <LoRa.h>
#include <DHT.h>

#define DHTPIN        5
#define DHTTYPE       DHT11
#define MQ135_PIN     A0
#define ALERT_PIN     2       // D4 = GPIO2

DHT dht(DHTPIN, DHTTYPE);

const int   GAS_THRESHOLD  = 100;
const float TEMP_THRESHOLD = 35.0;

String serialBuffer = "";

void setup() {
  Serial.begin(115200);
  delay(1000);
  dht.begin();

  pinMode(ALERT_PIN, OUTPUT);
  digitalWrite(ALERT_PIN, LOW);

  LoRa.setPins(15, 16, 4);
  if (!LoRa.begin(868E6)) {
    Serial.println("LoRa init failed!");
    while (1);
  }

  Serial.println("=== Transmitter Ready ===");
  Serial.println("GAS_THRESHOLD  : " + String(GAS_THRESHOLD));
  Serial.println("TEMP_THRESHOLD : " + String(TEMP_THRESHOLD));
}

// ── Non-blocking serial reader ───────────────────────────────────
String readSerialLine() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n') {
      String line = serialBuffer;
      line.trim();
      serialBuffer = "";
      return line;
    }
    serialBuffer += c;
  }
  return "";
}

// ── Send LoRa with gaps so receiver can process
void sendLoRa(String msg) {
  delay(500);
  LoRa.beginPacket();
  LoRa.print(msg);
  LoRa.endPacket();
  Serial.println("[TX] " + msg);
  delay(500);
}

void loop() {
// 1. Read serial FIRST before any delays 
  String cmd = readSerialLine();
  if (cmd == "AAA") {
    Serial.println("[!!!] Person/Vehicle command received from Pi!");
    digitalWrite(ALERT_PIN, HIGH);
    sendLoRa("ALERT:Person/Vehicle detected!");
    Serial.println("[!!!] Person/Vehicle ALERT sent via LoRa!");
    digitalWrite(ALERT_PIN, LOW);
  }

 // 2. Read sensors
  float temp = dht.readTemperature();
  float hum  = dht.readHumidity();
  int   gas  = analogRead(MQ135_PIN);

  if (isnan(temp) || isnan(hum)) {
    Serial.println("[ERROR] DHT read failed!");
    delay(2000);
    return;
  }

  // 3. Send sensor data
  String data = "Temp:" + String(temp, 1) +
                " Hum:"  + String(hum,  1) +
                " Gas:"  + String(gas);
  sendLoRa(data);

 // 4. Check fire/gas alert 
  bool tempAlert = (temp > TEMP_THRESHOLD);
  bool gasAlert  = (gas  < GAS_THRESHOLD);
  bool fireAlert = tempAlert || gasAlert;

  Serial.println("Temp:" + String(temp, 1) +
                 " Gas:" + String(gas) +
                 " | TempAlert:" + String(tempAlert ? "YES" : "NO") +
                 " GasAlert:"    + String(gasAlert  ? "YES" : "NO"));

  if (fireAlert) {
    digitalWrite(ALERT_PIN, HIGH);

    String reason = "";
    if (tempAlert && gasAlert) reason = "Temp+Gas HIGH";
    else if (tempAlert)        reason = "Temp:" + String(temp, 1) + "C";
    else if (gasAlert)         reason = "Gas:"  + String(gas);

    sendLoRa("FIRE ALERT:" + reason);
    Serial.println("[!!!] FIRE ALERT sent!");
    digitalWrite(ALERT_PIN, LOW);

  } else {
    digitalWrite(ALERT_PIN, LOW);
    Serial.println("Status: Normal");
  }

  delay(1000);
}