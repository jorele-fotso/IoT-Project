// TEST 4 - DFRobot C1001 mmWave radar (SEN0623), fall detection mode
// Library to install: "DFRobot_HumanDetection"
// Wiring: radar VIN = 5 V, GND = GND, radar TX -> Feather RX, radar RX -> Feather TX.
// Expected result every 2 seconds:
//   Presence: yes   Movement: active   Fall: no
// If you only see "Radar not found", swap the two numbers RADAR_RX_PIN and RADAR_TX_PIN.

#include <DFRobot_HumanDetection.h>

const int RADAR_RX_PIN = 38;      // Feather pin "RX" (receives from radar TX)
const int RADAR_TX_PIN = 39;      // Feather pin "TX" (sends to radar RX)
const int INSTALL_HEIGHT_CM = 270; // height of the radar above the floor

DFRobot_HumanDetection radar(&Serial1);

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("TEST 4 - C1001 radar");

  Serial1.begin(115200, SERIAL_8N1, RADAR_RX_PIN, RADAR_TX_PIN);

  Serial.println("Searching for the radar (can take 10 seconds)...");
  while (radar.begin() != 0) {
    Serial.println("Radar not found. Check 5 V, GND, TX/RX crossed.");
    delay(1000);
  }
  Serial.println("Radar found.");

  // Fall mode = radar on the ceiling, looking down.
  while (radar.configWorkMode(radar.eFallingMode) != 0) {
    Serial.println("Could not set fall mode, trying again...");
    delay(1000);
  }

  radar.dmInstallHeight(INSTALL_HEIGHT_CM);
  radar.dmFallTime(5);                             // person on the floor for 5 s = fall
  radar.dmUnmannedTime(1);                         // "nobody" after 1 s without a person
  radar.dmFallConfig(radar.eFallSensitivityC, 3);  // 0 to 3, 3 = most sensitive
  radar.sensorRet();                               // restart the radar with the new settings

  Serial.println("Radar ready.");
}

void loop() {
  int presence = radar.smHumanData(radar.eHumanPresence);  // 0 = nobody, 1 = somebody
  int movement = radar.smHumanData(radar.eHumanMovement);  // 0 = none, 1 = still, 2 = active
  int fall     = radar.getFallData(radar.eFallState);      // 0 = no fall, 1 = fall

  Serial.print("Presence: ");
  if (presence == 1) Serial.print("yes");
  else if (presence == 0) Serial.print("no");
  else Serial.print("read error");

  Serial.print("   Movement: ");
  if (movement == 0) Serial.print("none");
  else if (movement == 1) Serial.print("still");
  else if (movement == 2) Serial.print("active");
  else Serial.print("read error");

  Serial.print("   Fall: ");
  if (fall == 1) Serial.println("YES");
  else if (fall == 0) Serial.println("no");
  else Serial.println("read error");

  delay(2000);
}
