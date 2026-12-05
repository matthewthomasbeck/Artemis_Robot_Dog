# realsense_d430

**Manufacturer:** Intel RealSense
**Part number:** Depth Module D430 + Vision Processor D4 Board
**Datasheet:** [RealSense-D400-Series-Datasheet-Mar-2026.pdf](https://www.realsenseai.com/wp-content/uploads/2026/03/RealSense-D400-Series-Datasheet-Mar-2026.pdf)
**Weight:** 18 g for the module and the board. The module is 14 g and the D4 board is 4 g. The flat cable is extra.

## Supply

- Operating: 4.75 V to 5.25 V on the D4 board's USB VBUS, nominal 5 V
- Absolute maximum: 5.25 V

## Current

- Typical: not stated
- Maximum: 700 mA at 5 V on USB VBUS. At the datasheet's maximum operating mode the module is about 2.0 W and the D4 board is about 1.3 W.

## Details

- The Amazon listing is ASIN B0BSC5RVWT, a third-party bundle of the D430 module, a D4 board, and an I-flat cable. This is the current candidate for seeing stairs. It is not wired yet.
- Depth: stereo, with a wide infrared projector. The D4 board computes the depth. The module has no RGB sensor.
- Depth field of view: 87° horizontal by 58° vertical at 1280×720
- Shutter: global
- Closest depth, from the datasheet, depends on the resolution. 280 mm at 1280×720, 195 mm at 848×480, 175 mm at 640×480, 120 mm at 480×270, and 105 mm at 424×240. The listing's 0.1 m figure is that last row.
- Farthest depth: about 10 m. It depends on calibration, the scene, and the light.
- Use: indoor and outdoor
- Interface: USB 3.1 Gen 1 from the D4 board. USB 2.0 runs a shorter format list.
- Temperature: 0 °C to 50 °C case temperature while powered
- Module size: 70.7 mm × 14 mm × 10.5 mm. D4 board: 72.4 mm × 16 mm × 3.9 mm.

## Pins in use

- USB VBUS — power, 5 V, not connected. If this camera is added, the red wire comes from the Matek BEC. 700 mA does not fit beside the LavMicro-U on the Pi's 1.1 A USB budget. The BEC's 5.2 V output is inside the 4.75 V to 5.25 V window, so there is no diode.
- USB GND — ground, not connected. If added, it lands on a Pi USB ground.
- USB D+ — usb, not connected
- USB D− — usb, not connected
- USB SuperSpeed — usb, not connected. A Pi 4 USB 3 port is the data plug.

## Connector

USB-C on the Vision Processor D4 board, to the Pi. A 50-pin receptacle on that board takes the D430 module through the flat cable in the bundle. The module mounts with M1.6 screws onto a heat-dissipating surface, with thermal material behind the projector and the imagers. The D4 board mounts the same way, with thermal tape on the back of the ASIC.
