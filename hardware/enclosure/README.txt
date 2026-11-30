ELDERLY ROOM MONITOR - 3D-PRINTED BOX, VERSION 2
Outer size 118.8 x 92.8 x 36.4 mm. All sizes in mm.

FUSION 360
  File > Open > Open from my computer > ERM_box_v2_assembly.step
  Every part is its own body. Bodies called REF_... are the electronics (for checking only, do not print).
  To print from Fusion: right-click a body > Save as mesh (STL / 3MF).
  The folder STL_print already has every part turned the right way for the printer.

PARTS TO PRINT (PLA or PETG, 0.2 mm layers, 3 walls, 20 % infill, NO supports)
  base.stl                 1x  floor on the bed
  lid.stl                  1x  outside face on the bed (pillars point up)
  radar_tower.stl          1x  standing
  pcb_clamp_print_2x.stl   2x
  wall_bracket_35deg.stl   1x  only for the wall version, standing on its triangle end

SCREWS
  4x M3x10  lid                    2x M3x8  PCB clamps
  4x M3x6   SCD41                  2x M2.5x6 Feather (USB end)
  Ceiling: 2x screw 3.5-4 mm (head max 8.5 mm) + plugs, 65.2 mm apart in X and 32.5 mm in Y.
           Leave the heads 3 mm out, hang the box on the keyholes and slide it, then tighten from inside.
  Wall:    2x screw 4 mm + plugs for the bracket, then 2x M3x10 from inside the box into the bracket.
  Screws cut their own thread in the plastic. Turn slowly, do not overtighten.

ASSEMBLY (see layout_v2.png)
  1. SPS30: push it flat on the floor, air openings against the big window. The lid pillars hold it down.
  2. SCD41 in its chamber, header towards the wire notch.
  3. Feather on its posts: USB end at the service hole (2 screws), antenna end on the 2 pegs. Header pins must point UP.
  4. PCB on the 4 corner posts, then the 2 clamps.
  5. Radar on top of the tower, antenna side up (towards the lid), wires down through the tower and out of the slot (slot faces the SCD41 chamber).
     Fix the radar with a little double-sided tape or hot glue on the corners.
  6. Cable through the side hole OR the rear hole in the floor, cable tie around the cable and through the small block.
  7. Lid on, 4 screws.

USB-C SERVICE HOLE
  For reprogramming only. Unplug the 5 V adapter BEFORE you plug in the USB cable.

NEW IN VERSION 2
  SCD41 chamber moved away from the SPS30, double wall, air slots on two walls (cross-flow).
  Cool-air slots low and warm-air slots high for the regulator and ESP32.
  Keyhole mounting, rear cable exit, USB-C service hole, engraved labels, chamfered edges.
  Not done: divider rib in the SPS30 window and a lower box (both need the real parts / other cables).

VERSIONS
  Ceiling (fall mode): box flat on the ceiling, lid looks down.
  Wall (sleep mode):   bracket on the wall, thick end up. Box on the bracket, window/cable side down.
                       The box then looks 35 degrees down towards the bed.

TO CHANGE A SIZE
  erm_box_v2.py holds every dimension at the top (Python + CadQuery). Or edit the STEP directly in Fusion.
