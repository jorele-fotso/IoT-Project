// TEST 3 - SPS30 (dust / fine particles) in I2C mode
// Library to install: "Sensirion I2C SPS30"
// Wiring reminder: VDD = 5 V, SEL = GND (this selects I2C), SDA, SCL, GND.
// Expected result: you hear the small fan start, then every 2 seconds
//   PM1.0: 2.1   PM2.5: 3.4   PM4.0: 3.9   PM10: 4.1  (ug/m3)

#include <Wire.h>
#include <SensirionI2cSps30.h>

const int SDA_PIN = 3;
const int SCL_PIN = 4;

SensirionI2cSps30 sps30;

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("TEST 3 - SPS30");

  Wire.begin(SDA_PIN, SCL_PIN);
  sps30.begin(Wire, 0x69);               // 0x69 = I2C address of the SPS30

  sps30.stopMeasurement();               // clean state (an error here is normal)
  delay(100);

  int error = sps30.startMeasurement(SPS30_OUTPUT_FORMAT_OUTPUT_FORMAT_FLOAT);
  if (error != 0) {
    Serial.println("ERROR: SPS30 does not answer. Check 5 V, SEL to GND, SDA, SCL.");
  } else {
    Serial.println("SPS30 started. The fan must be turning.");
  }
}

void loop() {
  uint16_t ready = 0;
  sps30.readDataReadyFlag(ready);

  if (ready) {
    float pm1, pm25, pm4, pm10;          // mass of dust in ug/m3
    float n05, n1, n25, n4, n10;         // number of particles (not used here)
    float size;                          // typical particle size (not used here)

    int error = sps30.readMeasurementValuesFloat(pm1, pm25, pm4, pm10,
                                                 n05, n1, n25, n4, n10, size);
    if (error == 0) {
      Serial.print("PM1.0: ");
      Serial.print(pm1, 1);
      Serial.print("   PM2.5: ");
      Serial.print(pm25, 1);
      Serial.print("   PM4.0: ");
      Serial.print(pm4, 1);
      Serial.print("   PM10: ");
      Serial.print(pm10, 1);
      Serial.println("  (ug/m3)");
    } else {
      Serial.println("Read error");
    }
  }
  delay(2000);
}
