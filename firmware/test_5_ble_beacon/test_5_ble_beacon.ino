// TEST 5 - BLE beacons (the stickers on the medications)
// No library to install (BLE is included with the ESP32 board package).
// Board: Adafruit Feather ESP32-S3 2MB PSRAM
//
// What it does: every 3 seconds it lists the Bluetooth devices nearby.
// How to find YOUR beacon: hold it 5 cm from the board. It is the line with
// the strongest signal (RSSI closest to 0, for example -35) and "iBeacon: yes".
// Write down its MAC address: you need it in server/bridge/data.json.

#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>

BLEScan* scanner;

// This function is called once for every Bluetooth device that is seen.
class BeaconCallback : public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice device) {
    int rssi = device.getRSSI();          // signal strength, -30 = very close, -90 = far
    if (rssi < -75) return;               // too far away, ignore

    // An iBeacon has 25 bytes of "manufacturer data" starting with 4C 00 02 15.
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

    Serial.print("MAC: ");
    Serial.print(device.getAddress().toString().c_str());
    Serial.print("   RSSI: ");
    Serial.print(rssi);
    Serial.print("   iBeacon: ");
    if (isIBeacon) {
      Serial.print("yes  major=");
      Serial.print(major);
      Serial.print(" minor=");
      Serial.print(minor);
    } else {
      Serial.print("no");
    }
    if (rssi > -55) Serial.print("   <-- VERY CLOSE");
    Serial.println();
  }
};

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("TEST 5 - BLE beacon scan");

  BLEDevice::init("");
  scanner = BLEDevice::getScan();
  scanner->setAdvertisedDeviceCallbacks(new BeaconCallback(), true);  // true = report a device again and again
  scanner->setActiveScan(false);
  scanner->setInterval(100);
  scanner->setWindow(80);
}

void loop() {
  Serial.println("---- scanning 3 seconds ----");
  scanner->start(3, false);
  scanner->clearResults();
  delay(500);
}
