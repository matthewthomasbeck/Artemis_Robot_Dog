# raspberrypi_4b

**Manufacturer:** Raspberry Pi Ltd
**Part number:** Raspberry Pi 4 Model B
**Datasheet:** raspberry-pi-4-model-b-datasheet.pdf
**Weight:** 49 g

## Supply

- Operating: 5 V
- Absolute maximum: 6.0 V on the 5 V input

## Current

- Typical: 600 mA at 5 V, bare board, active
- Maximum: 1.25 A at 5 V, bare board under stress

## Details

- USB budget: 1.1 A total across the four USB-A sockets
- Supply rating: 3 A at 5 V, or 2.5 A if USB devices stay under 500 mA
- Logic: 3.3 V GPIO

## Pins in use

- USB-C VBUS — power, 5 V
- USB-C GND — ground
- Header 1 — 3V3, Arducam ribbon and MLX90640
- Header 2 — 5V, from the BEC
- Header 3 — GPIO2, SDA, MLX90640, I2C1
- Header 5 — GPIO3, SCL, MLX90640, I2C1
- Header 6 — GND, one of four returns to the BEC
- Header 9 — GND, MLX90640
- Header 14 — GND, one of four returns to the BEC
- Header 20 — GND, one of four returns to the BEC
- Header 25 — GND, one of four returns to the BEC
- J1 — upper USB 3.0, NCS2. The red wire is cut
- J2 — lower USB 3.0, LavMicro-U. The red wire stays in the socket
- J3 — upper USB 2.0, Pico
- J4 — lower USB 2.0, CANable. The red wire is cut

## Connector

USB-C power. 40-pin header. CSI, 15-pin 1.0 mm FFC. Two USB 3.0 type A and two USB 2.0 type A. With the header up and the ports facing you, the blue pair is toward the USB-C plug and the black pair is toward Ethernet. Header pins 3 and 5 already pull I2C1 up to 3.3 V.
