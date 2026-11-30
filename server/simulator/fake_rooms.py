"""
Fake rooms: sends invented data for rooms 1, 2 and 3, like three real Carivo devices.
Use it to test the server and the dashboards BEFORE the components arrive.

Install once:   sudo apt install python3-paho-mqtt     (or: pip install paho-mqtt)
Run:            python3 fake_rooms.py                  (server on this computer)
                python3 fake_rooms.py 192.168.1.100    (server on another computer)
Stop:           Ctrl + C
Every ~30 s one room "scans" a medication beacon. Room 2 has a fall sometimes.
The MQTT login is the lab device account from docker-compose.yml.
"""

import json
import random
import sys
import time

import os

import paho.mqtt.client as mqtt

HOST = sys.argv[1] if len(sys.argv) > 1 else "localhost"
ROOMS = ["1", "2", "3"]
BEACONS = ["aa:bb:cc:dd:ee:01", "aa:bb:cc:dd:ee:02", "aa:bb:cc:dd:ee:03"]

USER = os.environ.get("MQTT_DEVICE_USER", "esp32")
PASSWORD = os.environ.get("MQTT_DEVICE_PASSWORD", "carivo-device")

try:                                   # paho-mqtt 2.x
    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id="carivo-simulator")
except AttributeError:                 # paho-mqtt 1.x (Ubuntu package)
    client = mqtt.Client(client_id="carivo-simulator")
client.username_pw_set(USER, PASSWORD)
client.connect(HOST, 1883)
client.loop_start()

for room in ROOMS:
    client.publish("carivo/room/" + room + "/status", "online", retain=True)

co2 = {room: random.randint(500, 800) for room in ROOMS}
second = 0
print("Sending fake data to", HOST, "- press Ctrl+C to stop")

try:
    while True:
        for room in ROOMS:
            if second % 10 == 0:
                co2[room] = max(420, min(2000, co2[room] + random.randint(-30, 40)))
                air = {
                    "co2": co2[room],
                    "temp": round(random.uniform(20.5, 23.5), 1),
                    "hum": round(random.uniform(35, 50), 1),
                    "pm1": round(random.uniform(1, 4), 1),
                    "pm25": round(random.uniform(2, 8), 1),
                    "pm4": round(random.uniform(3, 9), 1),
                    "pm10": round(random.uniform(3, 10), 1),
                }
                client.publish("carivo/room/" + room + "/air", json.dumps(air))

            if second % 2 == 0:
                fall = 1 if (room == "2" and second % 120 >= 100) else 0
                radar = {"presence": 1, "movement": 1 if fall else random.choice([1, 2]), "fall": fall}
                client.publish("carivo/room/" + room + "/radar", json.dumps(radar))

        if second % 30 == 15:
            room = random.choice(ROOMS)
            med = {"mac": random.choice(BEACONS), "rssi": random.randint(-50, -35), "major": 1, "minor": 1}
            client.publish("carivo/room/" + room + "/med", json.dumps(med))
            print("Room", room, "scanned beacon", med["mac"])

        second += 1
        time.sleep(1)
except KeyboardInterrupt:
    for room in ROOMS:
        client.publish("carivo/room/" + room + "/status", "offline", retain=True)
    time.sleep(0.5)
    print("Stopped")
