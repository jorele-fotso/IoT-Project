// MABU ROOM MONITOR - main program
// One device per room. It reads:
//   - SCD41  : CO2, temperature, humidity
//   - SPS30  : dust (PM1.0, PM2.5, PM4.0, PM10)
//   - C1001  : radar (presence, movement, fall)
//   - BLE    : medication beacons held close to the device by the nurse
// and sends everything live by MQTT.
//
// MQTT topics (N = room number from config.h):
//   carivo/room/N/status   "online" / "offline"
//   carivo/room/N/air      {"co2":650,"temp":22.4,"hum":41.0,"pm1":2.1,"pm25":3.4,"pm4":3.9,"pm10":4.1}
//   carivo/room/N/radar    {"presence":1,"movement":2,"fall":0}
//   carivo/room/N/med      {"mac":"aa:bb:cc:dd:ee:ff","rssi":-42,"major":1,"minor":3}
//
// Libraries: Sensirion I2C SCD4x, Sensirion I2C SPS30, DFRobot_HumanDetection, PubSubClient
// Board: Adafruit Feather ESP32-S3 2MB PSRAM (keep the default partition scheme)

#include "config.h"

#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <SensirionI2cScd4x.h>
#include <SensirionI2cSps30.h>
#include <DFRobot_HumanDetection.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>

// ---------- objects ----------
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
SensirionI2cScd4x scd41;
SensirionI2cSps30 sps30;
DFRobot_HumanDetection radar(&Serial1);
BLEScan* scanner;

// ---------- MQTT topics ----------
const char* TOPIC_STATUS = "carivo/room/" ROOM_ID "/status";
const char* TOPIC_AIR    = "carivo/room/" ROOM_ID "/air";
const char* TOPIC_RADAR  = "carivo/room/" ROOM_ID "/radar";
const char* TOPIC_MED    = "carivo/room/" ROOM_ID "/med";

// ---------- which sensors answered at start ----------
bool scdOk = false;
bool spsOk = false;
bool radarOk = false;

// ---------- last values ----------
bool   haveScd = false;
int    co2 = 0;
float  temperature = 0;
float  humidity = 0;

bool   haveSps = false;
float  pm1 = 0, pm25 = 0, pm4 = 0, pm10 = 0;

unsigned long lastAir = 0;
unsigned long lastRadar = 0;
unsigned long lastMqttTry = 0;

// ---------- beacons ----------
// A beacon seen close to the device during the last scan.
struct SeenBeacon {
  char mac[18];
  int  rssi;
  int  major;
  int  minor;
};
const int MAX_SEEN = 5;
SeenBeacon seen[MAX_SEEN];
int seenCount = 0;

// Memory of the beacons we already sent, so one scan = one message.
struct SentBeacon {
  char mac[18];
  unsigned long when;
};
const int MAX_SENT = 10;
SentBeacon sent[MAX_SENT];
int sentNext = 0;

// Called by the Bluetooth part for every device it sees.
class BeaconCallback : public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice device) {
    int rssi = device.getRSSI();
    if (rssi < BEACON_RSSI_MIN) return;            // not close enough

    bool isIBeacon = false;
    int major = 0;
    int minor = 0;
    if (device.haveManufacturerData()) {
      auto data = device.getManufacturerData();
      if (data.length() >= 25 &&
          (uint8_t)data[0] == 0x4C && (uint8_t)data[1] == 0x00 &&
          (uint8_t)data[2] == 0x02 && (uint8_t)data[3] == 0x15) {
        isIBeacon = true;
        major = ((uint8_t)data[20] << 8) | (uint8_t)data[21];
        minor = ((uint8_t)data[22] << 8) | (uint8_t)data[23];
      }
    }
    if (ONLY_IBEACON && !isIBeacon) return;

    char mac[18];                                  // text like "aa:bb:cc:dd:ee:ff"
    strncpy(mac, device.getAddress().toString().c_str(), 17);
    mac[17] = 0;

    // Already in the list for this scan? Then only keep the strongest signal.
    for (int i = 0; i < seenCount; i++) {
      if (strcmp(seen[i].mac, mac) == 0) {
        if (rssi > seen[i].rssi) seen[i].rssi = rssi;
        return;
      }
    }
    if (seenCount < MAX_SEEN) {
      strncpy(seen[seenCount].mac, mac, 17);
      seen[seenCount].mac[17] = 0;
      seen[seenCount].rssi = rssi;
      seen[seenCount].major = major;
      seen[seenCount].minor = minor;
      seenCount++;
    }
  }
};

// true if this beacon was already sent less than BEACON_COOLDOWN_S ago
bool sentRecently(const char* mac) {
  for (int i = 0; i < MAX_SENT; i++) {
    if (strcmp(sent[i].mac, mac) == 0 &&
        millis() - sent[i].when < BEACON_COOLDOWN_S * 1000UL) {
      return true;
    }
  }
  return false;
}

void rememberSent(const char* mac) {
  strncpy(sent[sentNext].mac, mac, 17);
  sent[sentNext].mac[17] = 0;
  sent[sentNext].when = millis();
  sentNext = (sentNext + 1) % MAX_SENT;
}

// ---------- WiFi + MQTT ----------
void startWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Connecting to WiFi");
  for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) {   // wait max 20 s
    Serial.print(".");
    delay(500);
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("WiFi connected, IP ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("WiFi NOT connected yet (it keeps trying in the background)");
  }
}

// Keeps the MQTT connection alive. Tries again every 5 s if it is lost.
void keepMqtt() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (mqtt.connected()) {
    mqtt.loop();
    return;
  }
  if (millis() - lastMqttTry < 5000 && lastMqttTry != 0) return;
  lastMqttTry = millis();

  Serial.print("Connecting to MQTT... ");
  const char* user = (strlen(MQTT_USER) > 0) ? MQTT_USER : NULL;
  const char* pass = (strlen(MQTT_PASS) > 0) ? MQTT_PASS : NULL;

  // "offline" is sent automatically by the server if this device disappears.
  if (mqtt.connect("carivo-room-" ROOM_ID, user, pass, TOPIC_STATUS, 1, true, "offline")) {
    Serial.println("connected");
    mqtt.publish(TOPIC_STATUS, "online", true);
  } else {
    Serial.print("failed, code ");
    Serial.println(mqtt.state());
  }
}

// Sends a message and also shows it in the Serial Monitor.
void sendMessage(const char* topic, String text) {
  Serial.print(topic);
  Serial.print("  ");
  Serial.print(text);
  if (mqtt.connected()) {
    mqtt.publish(topic, text.c_str());
    Serial.println();
  } else {
    Serial.println("   (not sent: MQTT offline)");
  }
}

// ---------- sensors: start ----------
void startScd41() {
  scd41.begin(Wire, 0x62);
  scd41.wakeUp();
  scd41.stopPeriodicMeasurement();
  scd41.reinit();
  scdOk = (scd41.startPeriodicMeasurement() == 0);
  Serial.println(scdOk ? "SCD41 ok" : "SCD41 NOT found");
}

void startSps30() {
  sps30.begin(Wire, 0x69);
  sps30.stopMeasurement();
  delay(100);
  spsOk = (sps30.startMeasurement(SPS30_OUTPUT_FORMAT_OUTPUT_FORMAT_FLOAT) == 0);
  Serial.println(spsOk ? "SPS30 ok" : "SPS30 NOT found");
}

void startRadar() {
  Serial1.begin(115200, SERIAL_8N1, RADAR_RX_PIN, RADAR_TX_PIN);
  Serial.println("Searching for the radar...");

  for (int i = 0; i < 3 && !radarOk; i++) {        // 3 tries
    radarOk = (radar.begin() == 0);
  }
  if (!radarOk) {
    Serial.println("Radar NOT found");
    return;
  }
  radar.configWorkMode(radar.eFallingMode);        // ceiling, fall detection
  radar.dmInstallHeight(RADAR_HEIGHT_CM);
  radar.dmFallTime(5);
  radar.dmUnmannedTime(1);
  radar.dmFallConfig(radar.eFallSensitivityC, 3);
  radar.sensorRet();
  Serial.println("Radar ok");
}

void startBeacons() {
  BLEDevice::init("");
  scanner = BLEDevice::getScan();
  scanner->setAdvertisedDeviceCallbacks(new BeaconCallback(), true);
  scanner->setActiveScan(false);
  scanner->setInterval(100);
  scanner->setWindow(60);          // leaves time for WiFi between two listens
  Serial.println("Beacon scanner ok");
}

// ---------- sensors: read and send ----------
void readAir() {
  if (scdOk) {
    bool ready = false;
    scd41.getDataReadyStatus(ready);
    if (ready) {
      uint16_t c = 0;
      float t = 0, h = 0;
      if (scd41.readMeasurement(c, t, h) == 0 && c > 0) {
        co2 = c;
        temperature = t;
        humidity = h;
        haveScd = true;
      }
    }
  }

  if (spsOk) {
    uint16_t ready = 0;
    sps30.readDataReadyFlag(ready);
    if (ready) {
      float a, b, c, d, n05, n1, n25, n4, n10, size;
      if (sps30.readMeasurementValuesFloat(a, b, c, d, n05, n1, n25, n4, n10, size) == 0) {
        pm1 = a;
        pm25 = b;
        pm4 = c;
        pm10 = d;
        haveSps = true;
      }
    }
  }

  if (!haveScd && !haveSps) return;      // nothing to send yet

  // Build the JSON text, for example {"co2":650,"temp":22.4,...}
  String json = "{";
  if (haveScd) {
    json += "\"co2\":" + String(co2);
    json += ",\"temp\":" + String(temperature, 1);
    json += ",\"hum\":" + String(humidity, 1);
  }
  if (haveSps) {
    if (haveScd) json += ",";
    json += "\"pm1\":" + String(pm1, 1);
    json += ",\"pm25\":" + String(pm25, 1);
    json += ",\"pm4\":" + String(pm4, 1);
    json += ",\"pm10\":" + String(pm10, 1);
  }
  json += "}";
  sendMessage(TOPIC_AIR, json);
}

void readRadar() {
  if (!radarOk) return;

  int presence = radar.smHumanData(radar.eHumanPresence);  // 0 nobody, 1 somebody
  int movement = radar.smHumanData(radar.eHumanMovement);  // 0 none, 1 still, 2 active
  int fall     = radar.getFallData(radar.eFallState);      // 0 no, 1 fall

  if (presence > 1 || movement > 2 || fall > 1) return;    // read error, skip this time

  String json = "{";
  json += "\"presence\":" + String(presence);
  json += ",\"movement\":" + String(movement);
  json += ",\"fall\":" + String(fall);
  json += "}";
  sendMessage(TOPIC_RADAR, json);
}

void readBeacons() {
  seenCount = 0;
  scanner->start(1, false);        // listen for 1 second (the callback fills "seen")
  scanner->clearResults();

  for (int i = 0; i < seenCount; i++) {
    if (sentRecently(seen[i].mac)) continue;

    String json = "{";
    json += "\"mac\":\"" + String(seen[i].mac) + "\"";
    json += ",\"rssi\":" + String(seen[i].rssi);
    json += ",\"major\":" + String(seen[i].major);
    json += ",\"minor\":" + String(seen[i].minor);
    json += "}";
    sendMessage(TOPIC_MED, json);

    if (mqtt.connected()) rememberSent(seen[i].mac);   // if offline, try again next scan
  }
}

// ---------- setup + loop ----------
void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println();
  Serial.println("MABU ROOM MONITOR - room " ROOM_ID);

  Wire.begin(SDA_PIN, SCL_PIN);

  if (USE_SCD41)   startScd41();
  if (USE_SPS30)   startSps30();
  if (USE_RADAR)   startRadar();

  startWifi();
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setKeepAlive(60);

  if (USE_BEACONS) startBeacons();
}

void loop() {
  keepMqtt();

  if (millis() - lastAir >= AIR_EVERY_MS) {
    lastAir = millis();
    readAir();
  }

  if (millis() - lastRadar >= RADAR_EVERY_MS) {
    lastRadar = millis();
    readRadar();
  }

  if (USE_BEACONS) {
    readBeacons();                 // takes 1 second
  } else {
    delay(50);
  }
}
