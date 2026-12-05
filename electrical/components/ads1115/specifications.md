# ads1115

**Manufacturer:** Texas Instruments
**Part number:** ADS1115
**Datasheet:** ads1115.pdf
**Weight:** 2 g

## Supply

- Operating: 2.0 V to 5.5 V, used at 3.3 V
- Absolute maximum: 7 V on VDD

## Current

- Typical: 150 µA at 3.3 V, continuous conversion
- Maximum: not stated

## Pins in use

- 1 ADDR — logic, tied to GND, address 0x48
- 3 GND — ground, Pico pin 38
- 4 AIN0 — analog, pressure
- 5 AIN1 — analog, pressure
- 6 AIN2 — analog, pressure
- 7 AIN3 — analog, pressure
- 8 VDD — power, 3.3 V, Pico pin 36
- 9 SDA — logic, 3.3 V, Pico GP4 pin 6, I2C0 at 100 kHz
- 10 SCL — logic, 3.3 V, Pico GP5 pin 7, I2C0 at 100 kHz

## Connector

None on the bare chip. Decouple VDD to GND with 0.1 µF. Analog inputs stay between GND and VDD. Single-shot, ±4.096 V, 128 SPS.
