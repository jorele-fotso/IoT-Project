// TEST 2 - SCD41 (CO2, temperature, humidity)
// Library to install: "Sensirion I2C SCD4x" (it also installs "Sensirion Core")
// Expected result: a new line every 5 seconds, for example
//   CO2: 650 ppm   Temp: 22.4 C   Hum: 41.0 %
// Tip: breathe on the sensor, the CO2 value must go up.

#include <Wire.h>
#include <SensirionI2cScd4x.h>

const int SDA_PIN = 3;
const int SCL_PIN = 4;

SensirionI2cScd4x scd41;

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("TEST 2 - SCD41");

  Wire.begin(SDA_PIN, SCL_PIN);
  scd41.begin(Wire, 0x62);               // 0x62 = I2C address of the SCD41

  // Put the sensor in a clean state, then start measuring.
  scd41.wakeUp();
  scd41.stopPeriodicMeasurement();
  scd41.reinit();

  int error = scd41.startPeriodicMeasurement();
  if (error != 0) {
    Serial.println("ERROR: SCD41 does not answer. Run test 1 and check the wiring.");
  } else {
    Serial.println("SCD41 started. First value comes after about 5 seconds.");
  }
}

void loop() {
  bool ready = false;
  scd41.getDataReadyStatus(ready);

  if (ready) {
    uint16_t co2 = 0;
    float temperature = 0;
    float humidity = 0;

    int error = scd41.readMeasurement(co2, temperature, humidity);
    if (error == 0) {
      Serial.print("CO2: ");
      Serial.print(co2);
      Serial.print(" ppm   Temp: ");
      Serial.print(temperature, 1);
      Serial.print(" C   Hum: ");
      Serial.print(humidity, 1);
      Serial.println(" %");
    } else {
      Serial.println("Read error");
    }
  }
  delay(1000);
}
