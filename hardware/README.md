# Hardware

## `schematic/`

| File | Content |
|---|---|
| `main_schematic.pdf` | Full circuit (PDF export) |
| `schematic_room_monitor.pdf` | Room monitor board (PDF export) |
| `pcb_room_monitor.pdf` | PCB layout (PDF export) |
| `scd41.png`, `sps30.png` | Sensor connections |
| `kicad/main_schematic.kicad_sch` | Editable KiCad schematic, Rev 1.2 (Feather ESP32-S3, SCD41, SPS30, C1001 radar, 5 V to 3.3 V supply). Open with KiCad 10 or newer. |
| `kicad/main_schematic.kicad_pro` | KiCad project file: design rules and settings for the schematic above. Open this file in KiCad to open the project. |

## `pcb/`

| File | Content |
|---|---|
| `pcb_room_monitor_easyeda_v2.json` | Editable PCB in EasyEDA (Standard) format, version of 16 Nov 2026. In v2 the capacitor footprints were changed from 1206 to 0603 so all parts can be assembled by JLCPCB. Open in EasyEDA: File > Open > EasyEDA Source. Export BOM and Pick and Place from there to order. |

The modules (Feather, SCD41, SPS30, radar) are not soldered on the PCB: they plug into pin headers. Resistors, the diode and the 5 V to 3.3 V converter are on the PCB.

## `enclosure/` (3D-printed box)

- `README.txt`: print settings, screws and assembly steps (version 2).
- `*.step`: 3D models of version 2 (open in Fusion 360 or FreeCAD). `erm_box_v2.py` creates them.
- `stl/`: parts ready to print (version 2).
- `stl-old/`: other `base.stl` and `lid.stl` found in the shared folder (same size, different mesh). Daniel: keep one version and delete the other.

Newer versions of the box generator (Python + CadQuery). Run `python erm_box_vN.py out/` to create the STL and STEP files in `out/`:

| File | What changed |
|---|---|
| `erm_box_v3.py` | Better passive cooling, no fan (a fan would disturb the SPS30): air slots in the lid, taller and wider chimney slots, a third group of warm-air slots behind the radar. |
| `erm_box_v4.py` | Cable management: 3 cable-tie anchors, guard walls around the two keyholes. PCB seat corrected to the real board size (29.3 x 16.0 mm). |
| `erm_box_v5.py` | Latest version. Cable-tie tunnels are bigger with free space at both ends, so ties are easy to push through. The power-cable block moved off the SPS30 rib. Only the base and lid change, the other parts stay as in v2. |

The STL files in `stl/` are still version 2. Print v5 by running `erm_box_v5.py` first.
