# Carivo - IoT-Project

School IoT project (LGK, BTS Communication Technologies).
A Carivo box on the ceiling of an elderly person's room measures the air, detects presence and falls,
and records when a medication is given. This repository holds everything needed to run it.

## How it works

```
Carivo box (ESP32-S3 + sensors) --Wi-Fi/MQTT--> Mosquitto --> Telegraf --+--> InfluxDB ----+--> Grafana
                                                                       +--> Prometheus --+
```

| Part | Role |
|---|---|
| Mosquitto | Receives the MQTT messages from the boxes |
| Telegraf | Adds resident and medication names, writes to InfluxDB and Prometheus |
| InfluxDB | Sensor history |
| Prometheus | Server health (CPU, memory, disk) and latest sensor values |
| Grafana | Dashboards "Carivo - Rooms live" and "Carivo - Server health" |

## Start the server

Needs Docker. On the test server, or any computer:

```bash
git clone https://github.com/jorele-fotso/IoT-Project.git
cd IoT-Project/server
docker compose up -d
```

Test without hardware (sends fake data for rooms 1, 2 and 3):

```bash
sudo apt install python3-paho-mqtt     # once
python3 simulator/fake_rooms.py        # Ctrl+C to stop
```

| Service | Address | Lab login |
|---|---|---|
| Grafana | `http://<server-ip>:3000` | admin / carivo-lab |
| InfluxDB | `http://<server-ip>:8086` | admin / carivo-lab, token `carivo-lab-token` |
| Prometheus | `http://<server-ip>:9090` | none |
| MQTT (boxes) | `<server-ip>:1883` | esp32 / carivo-device |

The lab passwords are defaults in `server/docker-compose.yml`. To change one, copy `server/.env.example` to `server/.env` and edit it.

## MQTT format (N = room number)

| Topic | Message |
|---|---|
| `carivo/room/N/air` | `{"co2":650,"temp":22.4,"hum":41.0,"pm1":2.1,"pm25":3.4,"pm4":3.9,"pm10":4.1}` |
| `carivo/room/N/radar` | `{"presence":1,"movement":2,"fall":0}` |
| `carivo/room/N/med` | `{"mac":"aa:bb:cc:dd:ee:01","rssi":-42}` |
| `carivo/room/N/status` | `online` / `offline` |

Residents and medications: edit the two tables in `server/telegraf/telegraf.conf`, then `docker compose restart telegraf`.

## Test server (lab)

Ubuntu VM on VMware Fusion - login: iotserver password: test..123 - IP 192.168.188.154 (Wi-Fi BTS-COT).
The IP can change: check it with `ip -br a`.

## Repository

Each folder has its own README.

| Folder | Content | Owner |
|---|---|---|
| `server/` | Docker Compose, Mosquitto, Telegraf, InfluxDB, Prometheus, Grafana, simulator | Jorèle, Noé (MQTT) |
| `firmware/` | ESP32 test sketches and main code | Abdul, Daniel, David, Jawad |
| `hardware/` | Schematic, PCB, 3D-printed enclosure | Jawad, Daniel |
| `docs/` | Overview, parts list, data format | All |

Rules: never push to `main`; one branch and one reviewed pull request per change; English everywhere.
