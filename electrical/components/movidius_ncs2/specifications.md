# movidius_ncs2

**Manufacturer:** Intel
**Part number:** NCSM2485.DK, Neural Compute Stick 2
**Datasheet:** [ncs2-data-sheet.pdf](https://www.intel.com/content/dam/develop/public/us/en/documents/ncs2-data-sheet.pdf)
**Weight:** 28 g

## Supply

- Operating: 5 V from USB
- Absolute maximum: not stated

## Current

- Typical: 0.5 W at 5 V, about 100 mA, light workload
- Maximum: 2 W at 5 V, about 400 mA. Intel's OpenVINO support reply gives 0.5 W to 2 W depending on the model. A loaded stick measured about 1.4 W before inference started.

## Details

- Processor: Movidius Myriad X, 16 SHAVE cores at 700 MHz
- Compute: about 1 trillion operations per second at 16-bit float
- Memory: about 500 MB. Intel reserves 100 MB of that for loading the intermediate representation, leaving about 400 MB for networks.
- Model file: OpenVINO IR, an `.xml` and a `.bin`. Shapes must be fixed. The device name in OpenVINO is `MYRIAD`.
- Software: OpenVINO through the 2022.3 release. Later releases removed the Myriad plugin.
- Size: 72.5 mm × 27 mm × 14 mm
- Temperature: 0 °C to 40 °C

## Pins in use

- VBUS — power, 5 V
- GND — ground
- D+ — usb
- D− — usb
- SSTX — usb 3
- SSRX — usb 3

## Connector

USB-A plug built onto the stick. USB 3.1, and it also runs on a USB 2.0 port. Several networks can sit in the 500 MB at once, and they share the one chip. This stick is the inference device for now. The Coral folder stays as the earlier choice.
