# wire

**Manufacturer:** not stated for the silicone. The jumpers are XINGYHENG, ASIN B07S62XN5M.
**Part number:** not stated
**Datasheet:** none. The jumper listing is the source for that wire.
**Weight:** not stated

## Supply

- The 10 AWG and the 14 AWG are 200°C silicone-wrapped copper
- The jumpers are 24 AWG tinned copper, PVC insulation, female to female, 2.54 mm. The listing rates them 2 A and 25 V. Each piece is 200 mm. It calls the wire solid. One line prints 0°C to 40°C and another prints −20°C to 85°C.

## Current

- 10 AWG carries the trunk, about 90 A in the combined run
- 14 AWG carries one actuator branch, 7.5 A working and 11 A peak, and the BEC input
- A jumper carries a 5.2 V branch, a 3.3 V branch, a sensor ground, or a signal. The 5.2 V return is 3.274 A split across four jumpers, on Pi pins 6, 14, 20, and 25. Even share is 0.82 A each.

## Details

Lengths of the silicone runs are not measured. The combined run used 15 cm of 10 AWG as a stand-in and saw about 0.21 V at 90.36 A. A jumper is 200 mm, so a longer span is outside this set.

Colors on hand:

- 10 AWG silicone: red, black
- 14 AWG silicone: red, black, white, blue, green, yellow
- Jumpers: red, yellow, white, black, blue

## Where each wire is used

- 10 AWG red — VBAT+ trunk, and the short lead from pack 1 + to the fuse
- 10 AWG black — the return trunk, and the series link from pack 1 − to pack 2 +
- 14 AWG red — one actuator positive, and the BEC input
- 14 AWG black — one actuator return, and the BEC ground on the battery side
- Jumper black — Pi pins 6, 14, 20, and 25 back to the BEC, the LD19 ground, and the TF-Luna ground
- Jumper red — 5.2 V from the BEC output, including the runs after the two diodes
- Jumper blue — 3.3 V from the Pi and from the Pico
- Jumper black — LD19 ground to Pico pin 3, and TF-Luna ground to Pico pin 13
- Jumper yellow — CAN_H, and SCL
- Jumper white — CAN_L, and SDA
- 14 AWG white, blue, green, and yellow are not used

## Connector

The battery trunk and the actuator branches stay on the silicone. The jumpers stay off that trunk. A USB cable keeps its own red, black, green, and white. Green inside a USB cable is data. The actuator plug is the XT30(2+2). The lidar cables and the Arducam ribbon stay the manufacturer's cable.
