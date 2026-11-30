// TEST 6 - WiFi + MQTT
// Library to install: "PubSubClient" (by Nick O'Leary)
// Before: start the server (see README) and write your WiFi + server IP below.
// Expected result: "WiFi connected", "MQTT connected", then a message every 5 s.
// On the PC you can watch it with:  mosquitto_sub -h localhost -u telegraf -P carivo-telegraf -t "carivo/#" -v

#include <WiFi.h>
#include <PubSubClient.h>

const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";
const char* MQTT_HOST = "192.168.188.154";   // IP address of the PC / server with Mosquitto
const int   MQTT_PORT = 1883;
const char* MQTT_USER = "esp32";           // lab account, see README
const char* MQTT_PASS = "carivo-device";

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
int counter = 0;

// Called when a message arrives on a topic we subscribed to.
void messageReceived(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message on ");
  Serial.print(topic);
  Serial.print(": ");
  for (unsigned int i = 0; i < length; i++) Serial.print((char)payload[i]);
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("TEST 6 - WiFi + MQTT");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }
  Serial.println();
  Serial.print("WiFi connected, my IP is ");
  Serial.println(WiFi.localIP());

  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(messageReceived);
}

void loop() {
  if (!mqtt.connected()) {
    Serial.print("Connecting to MQTT... ");
    if (mqtt.connect("carivo-test", MQTT_USER, MQTT_PASS)) {
      Serial.println("MQTT connected");
      mqtt.subscribe("carivo/test/in");      // send something to this topic from the PC
    } else {
      Serial.print("failed, code ");
      Serial.println(mqtt.state());        // -2 = server not reachable (IP or firewall)
      delay(3000);
      return;
    }
  }
  mqtt.loop();

  static unsigned long lastSend = 0;
  if (millis() - lastSend > 5000) {
    lastSend = millis();
    counter++;
    String text = "hello " + String(counter);
    mqtt.publish("carivo/test/out", text.c_str());
    Serial.println("Sent: " + text);
  }
}
