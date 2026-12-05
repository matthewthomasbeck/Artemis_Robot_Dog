# mpu6050

**Manufacturer:** HiLetgo
**Part number:** GY-521
**Datasheet:** mpu-6050.pdf for the chip. The module listing publishes no board drawing.
**Weight:** not stated

## Supply

- Operating: 3.3 V from Pico pin 36
- Absolute maximum: 5 V on VCC

## Current

- Typical: 3.9 mA at 3.3 V, gyro, accelerometer, and DMP. The listing does not state a separate module current
- Maximum: not stated

## Details

- ASIN B01DK83ZYQ. Listing part 3-01-0122-A
- Gyroscope: ±250, ±500, ±1000, ±2000 °/s
- Accelerometer: ±2, ±4, ±8, ±16 g
- 16-bit, I2C
- Address: 0x68 with AD0 at ground

## Pins in use

- VCC — power, 3.3 V, Pico pin 36
- GND — ground, Pico pin 38
- SDA — logic, 3.3 V, Pico GP4 pin 6, I2C0 at 100 kHz
- SCL — logic, 3.3 V, Pico GP5 pin 7, I2C0 at 100 kHz
- AD0 — logic, tied to GND, address 0x68
- INT — open
- XDA — open
- XCL — open

## Connector

8-pin header. No capacitor is added. The chip's REGOUT and CPOUT pins are on the module, not on this header.
