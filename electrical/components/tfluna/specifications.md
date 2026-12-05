# tfluna

**Manufacturer:** Benewake
**Part number:** TF-Luna
**Datasheet:** tf-luna-user-manual.pdf
**Weight:** 4 g

## Supply

- Operating: 3.7 V to 5.2 V, used at 5.2 V from the Matek BEC
- Absolute maximum: 5.2 V

## Current

- Typical: 70 mA at 5 V
- Maximum: 150 mA at 5 V

## Details

- Interface: UART 115200 baud, 8 data bits, no parity, 1 stop bit. Logic is 3.3 V.

## Pins in use

- 1 +5V — power, 5.2 V, Matek BEC output
- 2 RXD — logic, 3.3 V, not connected
- 3 TXD — logic, 3.3 V, Pico GP9 pin 12, UART1 RX
- 4 GND — ground, 5 V rail return
- 5 mode — logic, left open for UART
- 6 ready — logic, 3.3 V, not connected

## Connector

6-pin, 1.25 mm pitch. No over-voltage protection and no reverse-polarity protection. The Pico receives only. Pin 5 tied to GND would select I2C instead of UART.
