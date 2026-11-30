# Simulation

A web page that shows how the whole system behaves with 3 rooms, without any hardware or server.
Open it in a browser (double-click). Nothing to install.

| File | Content |
|---|---|
| `mabu_3room_simulator.html` | Interactive 3-room simulation: the nurse station screen, the data path from the box to the dashboard, and the device of each room. Click a sensor to "unplug" it and see what the nurse sees. Shows medication scans, falls and the planned fall email to the nurse. |
| `mabu_simulator_screenshot.jpg` | Screenshot of the simulator. |

The simulator was made before the product was renamed, so it still says "MABU" and "bridge.py".
Today the server uses Telegraf instead of the bridge, and the topics start with `carivo/` (see the main README).
The fall email exists only in the simulator for now.
