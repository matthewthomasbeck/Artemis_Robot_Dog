# mlx90640

**Manufacturer:** Melexis
**Part number:** MLX90640ESF-BAA-000-TU
**Datasheet:** mlx90640.pdf
**Weight:** 3 g

## Supply

- Operating: 3.0 V to 3.6 V, used at 3.3 V
- Absolute maximum: 5 V

## Current

- Typical: not stated
- Maximum: 23 mA at 3.3 V

## Details

- Field of view: 110° × 75°
- Address: 0x33

## Pins in use

- 1 SDA — logic, 3.3 V, Pico GP14 pin 19, I2C1 at 400 kHz
- 2 VDD — power, 3.3 V, Pico pin 36
- 3 GND — ground, Pico pin 18
- 4 SCL — logic, 3.3 V, Pico GP15 pin 20, I2C1 at 400 kHz

## Connector

TO-39, four leads. I2C pull-ups to 3.3 V. Refresh is 8 Hz. The camera is on its own bus, not on the IMU and ADS1115 bus.
