// TEST 1 - I2C scan
// Goal: check that the SCD41 and the SPS30 are wired correctly.
// Expected result in the Serial Monitor (115200 baud):
//   Found device at 0x62  -> SCD41
//   Found device at 0x69  -> SPS30
// Board: Adafruit Feather ESP32-S3 2MB PSRAM

#include <Wire.h>

const int SDA_PIN = 3;   // Feather pin "SDA"
const int SCL_PIN = 4;   // Feather pin "SCL"

void setup() {
  Serial.begin(115200);
  delay(2000);                     // time to open the Serial Monitor
  Wire.begin(SDA_PIN, SCL_PIN);
  Serial.println("TEST 1 - I2C scan");
}

void loop() {
  int found = 0;

  for (int address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    int error = Wire.endTransmission();   // 0 means "a device answered"

    if (error == 0) {
      found++;
      Serial.print("Found device at 0x");
      Serial.print(address, HEX);
      if (address == 0x62) Serial.print("  -> SCD41 (CO2, temperature, humidity)");
      if (address == 0x69) Serial.print("  -> SPS30 (dust)");
      Serial.println();
    }
  }

  if (found == 0) {
    Serial.println("Nothing found. Check: 3V3/5V, GND, SDA, SCL, pull-up resistors, SPS30 SEL to GND.");
  }
  Serial.println("----");
  delay(3000);
}
