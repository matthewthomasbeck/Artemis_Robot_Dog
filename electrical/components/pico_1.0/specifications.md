# pico_1.0

**Manufacturer:** Raspberry Pi Ltd
**Part number:** Raspberry Pi Pico
**Datasheet:** raspberry-pi-pico-datasheet.pdf
**Weight:** 5 g

## Supply

- Operating: 1.8 V to 5.5 V on VSYS, 5 V ±10% on VBUS
- Absolute maximum: 5.5 V on VSYS

## Current

- Typical: 9 mA at 5 V, BOOTSEL, USB idle
- Maximum: not stated. Keep an external load on 3V3 under 300 mA

## Details

- Logic: 3.3 V GPIO, not 5 V tolerant

## Pins in use

- 2 GP1 — logic, 3.3 V, UART0 RX, LD19 Tx
- 3 GND — ground, LD19 GND and PWM
- 6 GP4 — logic, 3.3 V, I2C0 SDA at 100 kHz, MPU6050 and ADS1115
- 7 GP5 — logic, 3.3 V, I2C0 SCL at 100 kHz, MPU6050 and ADS1115
- 12 GP9 — logic, 3.3 V, UART1 RX, TF-Luna TXD
- 13 GND — ground, TF-Luna
- 36 3V3 — power, 3.3 V to the MPU6050, the ADS1115, and the FSR402 dividers
- 38 GND — ground, I2C0 and the 10 kΩ pull-downs
- 40 VBUS — power, 5.2 V from the BEC. The USB red wire is cut
- USB D−, D+, GND — Pi socket J3, the upper USB 2.0

## Connector

40-pin header, 2.54 mm. Micro-USB. The Pico listens on both UARTs and does not transmit to either lidar. GP14, GP15, and pin 18 are not used. The MLX90640 is on the Pi.
