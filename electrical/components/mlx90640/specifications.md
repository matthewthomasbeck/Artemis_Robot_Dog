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

- 1 SDA — logic, 3.3 V, Pi header pin 3, GPIO2, I2C1 on /dev/i2c-1
- 2 VDD — power, 3.3 V, Pi header pin 1
- 3 GND — ground, Pi header pin 9
- 4 SCL — logic, 3.3 V, Pi header pin 5, GPIO3, I2C1 on /dev/i2c-1

## Connector

TO-39, four leads. Header pins 3 and 5 already pull this bus up to 3.3 V. No extra resistor is fitted. Refresh is 8 Hz. The camera is not on the Pico bus. Pico GP14, GP15, and pin 18 stay open.
