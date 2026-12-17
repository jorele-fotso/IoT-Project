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

### From the sensor to the screen (latest version)

1. **In the room.** The box (Adafruit Feather ESP32-S3) reads the SCD41 (CO2, temperature, humidity) and the SPS30 (dust) every 10 s, and the C1001 radar (presence, movement, fall) every 2 s.
2. **Medication.** Each medication has a Bluetooth beacon. The nurse holds it close to the box (about 20 cm) and the box sends its MAC address.
3. **Sending.** The box sends everything over Wi-Fi to Mosquitto (MQTT), on `carivo/room/N/...`. If it loses power, Mosquitto marks the room `offline`.
4. **Translating.** Telegraf turns the room number into the resident name and the beacon MAC into the medication name, then writes to InfluxDB (history) and Prometheus (latest values and server health).
5. **Showing.** Grafana shows the live rooms dashboard for the nurses, and a server health dashboard.

Hardware: see `hardware/` (schematic, PCB, 3D-printed box). A browser simulation of the whole system is in `simulation/`.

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
| `simulation/` | 3-room browser simulation of the whole system | Jawad |

## Who made what

| Part | Made by |
|---|---|
| SCD41 (CO2, temperature, humidity) | Jawad |
| C1001 mmWave radar | David |
| SPS30 (dust) | Daniel |
| Medication beacons (first RFID badges) | Abdul |
| MQTT (Mosquitto) | Noé |
| InfluxDB, Grafana, server | Jorèle |
| Main schematic, PCB | Jawad (all helped on the schematics) |
| 3D-printed box | Daniel, Jawad |
| Documentation and presentation | Jawad |

Project supervisor: Steven Macedo.

## Project history

| Date | What happened |
|---|---|
| 11 Oct 2026 | Repository created |
| 12 Oct 2026 | Schematic Rev 1.0 reviewed by the supervisor (power, ESP32 symbol, SPS30 pins, radar choice, capacitors) |
| 14 Oct 2026 | README with team and server info |
| 19 Oct 2026 | Mosquitto, Telegraf and the data simulator added |
| 20 Oct 2026 | PCB drawn in EasyEDA; modules plug into pin headers |
| 21 Oct 2026 | Schematic Rev 1.2 with the Adafruit Feather ESP32-S3 |
| 10 Nov 2026 | 3D-printed box started: ceiling version and wall version (35° bracket) |
| 11 Nov 2026 | Medication RFID badges replaced by Bluetooth beacons; test sketches and main code for 3 rooms |
| 16 Nov 2026 | PCB v2: all parts on the PCB, ready for JLCPCB assembly. No fan in the box (it would disturb the SPS30) |
| 18 Nov 2026 | Pull request #2: MQTT and Telegraf merged |
| 30 Nov 2026 | Product renamed **Carivo**; server reorganised (Telegraf, Prometheus, ready dashboards); firmware, hardware and docs folders added; KiCad and EasyEDA sources, box v3 to v5, parts list v2 and the simulator added |
| 14 Dec 2026 | Mouser order shipped: SPS30, SCD41 and 5 V adapters received (see `docs/README.md`). Evaluation moved to the next semester |
| 17 Dec 2026 | Parts counted: 5 ESP32-S3 Feather, 5 C1001 radar, 5 SPS30, 5 SCD41, 5 adapters |

Still open: fall alert email to the nurse (only in the simulator so far), watchdog timer in the main code, "no movement for too long" alarm (proposed).

Rules: never push to `main`; one branch and one reviewed pull request per change; English everywhere.
