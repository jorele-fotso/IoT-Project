// ===== SETTINGS - this is the only file you change for each room =====

// --- Which room is this device in? Use "1", "2" or "3" (add "4", "5"... later) ---
#define ROOM_ID        "1"

// --- WiFi ---
#define WIFI_SSID      "YOUR_WIFI_NAME"
#define WIFI_PASS      "YOUR_WIFI_PASSWORD"

// --- MQTT server (the PC / school server where Mosquitto runs) ---
#define MQTT_HOST      "192.168.188.154"
#define MQTT_PORT      1883
#define MQTT_USER      "esp32"          // lab account, see README
#define MQTT_PASS      "carivo-device"

// --- Which parts are connected? 1 = yes, 0 = no (useful while testing) ---
#define USE_SCD41      1
#define USE_SPS30      1
#define USE_RADAR      1
#define USE_BEACONS    1

// --- Pins of the Adafruit Feather ESP32-S3 ---
#define SDA_PIN        3           // Feather pin "SDA"
#define SCL_PIN        4           // Feather pin "SCL"
#define RADAR_RX_PIN   38          // Feather pin "RX"  <- radar TX
#define RADAR_TX_PIN   39          // Feather pin "TX"  -> radar RX

// --- Radar ---
#define RADAR_HEIGHT_CM   270      // height of the radar above the floor

// --- Medication beacons ---
#define BEACON_RSSI_MIN   -55      // beacon must be this close to count as "scanned" (-40 = closer, -70 = further)
#define BEACON_COOLDOWN_S 60       // the same beacon is not registered twice within this time
#define ONLY_IBEACON      1        // 1 = ignore phones, headphones... and keep only iBeacons

// --- How often we send ---
#define AIR_EVERY_MS      10000    // air quality every 10 s
#define RADAR_EVERY_MS    2000     // radar every 2 s
