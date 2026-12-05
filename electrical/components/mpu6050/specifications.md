# mpu6050

**Manufacturer:** InvenSense
**Part number:** MPU-6050
**Datasheet:** mpu-6050.pdf
**Weight:** 1 g

## Supply

- Operating: 2.375 V to 3.46 V, used at 3.3 V
- Absolute maximum: 6 V on VDD

## Current

- Typical: 3.9 mA at 3.3 V, gyro, accelerometer, and DMP
- Maximum: not stated

## Pins in use

- 1 CLKIN — logic, tied to GND
- 8 VLOGIC — power, 3.3 V, tied to VDD
- 9 AD0 — logic, tied to GND, address 0x68
- 10 REGOUT — bypass to GND
- 11 FSYNC — logic, tied to GND
- 12 INT — logic, 3.3 V, open until the firmware uses it
- 13 VDD — power, 3.3 V, Pico pin 36
- 18 GND — ground, Pico pin 38
- 20 CPOUT — charge-pump capacitor to GND
- 23 SCL — logic, 3.3 V, Pico GP5 pin 7, I2C0 at 100 kHz
- 24 SDA — logic, 3.3 V, Pico GP4 pin 6, I2C0 at 100 kHz

## Connector

None. QFN-24, 4 mm × 4 mm × 0.9 mm. Pins 19, 21, and 22 stay unconnected.
