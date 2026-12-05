# ld19

**Manufacturer:** LDROBOT
**Part number:** LD19
**Datasheet:** ld19.pdf
**Weight:** 45 g, without the cable

## Supply

- Operating: 4.5 V to 5.5 V, used at 5.2 V from the Matek BEC
- Absolute maximum: 5.5 V

## Current

- Typical: 180 mA at 5 V, running
- Maximum: 300 mA at 5 V, startup

## Details

- Interface: UART 230400 baud, 8 data bits, no parity, 1 stop bit, transmit only

## Pins in use

- 1 Tx — logic, 3.3 V, Pico GP1 pin 2, UART0 RX
- 2 PWM — logic, tied to GND, internal 10 Hz scan
- 3 GND — ground, 5 V rail return
- 4 P5V — power, 5.2 V, Matek BEC output

## Connector

ZH1.5 4-pin, 1.5 mm pitch. The Pico receives only.
