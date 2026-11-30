# Firmware - Carivo box (Adafruit Feather ESP32-S3)

## Prepare the Arduino IDE

1. Boards Manager: install **esp32** (by Espressif).
2. Tools > Board: **Adafruit Feather ESP32-S3 2MB PSRAM**.
3. Library Manager: `Sensirion I2C SCD4x`, `Sensirion I2C SPS30`, `DFRobot_HumanDetection`, `PubSubClient`.
4. Serial Monitor speed: **115200**.

## Wiring (same as the PCB)

| Module | Pin | Feather |
|---|---|---|
| SCD41 | VIN / GND | 3.3 V / GND |
| SCD41, SPS30 | SDA / SCL | GPIO3 / GPIO4 |
| SPS30 | VDD / GND / SEL | 5 V / GND / GND (selects I2C) |
| C1001 radar | VIN / GND | 5 V / GND |
| C1001 radar | TX / RX | GPIO38 (RX) / GPIO39 (TX) |
| Beacons | Bluetooth | no wire |

## 1. Test each part

| Sketch | Tests | It works when you see |
|---|---|---|
| `test_1_i2c_scan` | SCD41 + SPS30 wiring | `0x62 -> SCD41` and `0x69 -> SPS30` |
| `test_2_scd41` | CO2, temperature, humidity | a line every 5 s |
| `test_3_sps30` | dust | PM values every 2 s |
| `test_4_radar_c1001` | radar | `Presence: yes` under the radar |
| `test_5_ble_beacon` | beacons | `iBeacon: yes` and `VERY CLOSE` at 5 cm |
| `test_6_wifi_mqtt` | Wi-Fi + MQTT | `MQTT connected` and `Sent: hello 1` |

Test 5: write down the MAC address of each beacon and put them in `server/telegraf/telegraf.conf`.
Test 6: set the Wi-Fi name and password at the top of the sketch.

## 2. Main code (`room_monitor/`)

Edit only `config.h`: `ROOM_ID` ("1", "2", "3"...), Wi-Fi name and password, `MQTT_HOST` (server IP).
The MQTT account (`esp32` / `carivo-device`) is already set. Upload once per box.

The box sends air values every 10 s and radar values every 2 s on `carivo/room/N/...` (see the main README).

## Problems

- Test 1 finds nothing: check power, GND, SDA/SCL swapped, SPS30 SEL to GND.
- Radar not found: swap `RADAR_RX_PIN` and `RADAR_TX_PIN`.
- MQTT error -2: wrong server IP, or the box and the server are not on the same network.
- MQTT error 4 or 5: wrong MQTT user or password.
- Wi-Fi asking for a username (enterprise Wi-Fi): not supported, use a phone hotspot.

The radar runs in fall mode (ceiling): presence, movement and falls, no breathing. This is a school prototype, not a medical device.
