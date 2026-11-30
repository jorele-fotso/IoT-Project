# Simulation

A web page that shows how the whole system behaves with 3 rooms, without any hardware or server.
Nothing to install: it opens in any web browser (Firefox, Chrome, Safari, Edge).

## Open it in your browser

**Easiest - one click:** [open the simulator](https://htmlpreview.github.io/?https://github.com/jorele-fotso/IoT-Project/blob/main/simulation/mabu_3room_simulator.html)

GitHub shows only the code of an HTML file, not the page; this link displays the page instead.

**If the link shows a blank page - download it (1 minute):**

1. On GitHub, click `mabu_3room_simulator.html` in the file list above this text.
2. Top right of the code, click the **Download raw file** button (arrow pointing down).
3. Open your **Downloads** folder and double-click the file. It opens in your browser.
   On a Mac, if it opens in the wrong app: right-click the file > **Open With** > Firefox or Safari.

**If you already cloned the repository:** double-click `simulation/mabu_3room_simulator.html`.

No server and no account are needed. With an Internet connection the page uses its normal fonts; offline it still works with the default fonts.

## Files

| File | Content |
|---|---|
| `mabu_3room_simulator.html` | Interactive 3-room simulation: the nurse station screen, the data path from the box to the dashboard, and the device of each room. Click a sensor to "unplug" it and see what the nurse sees. Shows medication scans, falls and the planned fall email to the nurse. |
| `mabu_simulator_screenshot.jpg` | Screenshot of the simulator. |

The simulator was made before the product was renamed, so it still says "MABU" and "bridge.py".
Today the server uses Telegraf instead of the bridge, and the topics start with `carivo/` (see the main README).
The fall email exists only in the simulator for now.
