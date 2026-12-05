# b003503

**Manufacturer:** Arducam
**Part number:** B003503
**Datasheet:** ov5647-camera-module.pdf
**Weight:** 23 g

## Supply

- Operating: 3.3 V
- Absolute maximum: not stated for the module

## Current

- Typical: not stated
- Maximum: 300 mA at 3.3 V

## Details

- Sensor: OmniVision OV5647, 5 MP, 2592 × 1944
- Lens: M12, 130° diagonal, 100° horizontal
- IR-cut: motorized, switches with the onboard light sensor
- IR LEDs: two boards, fed from the camera's 3.3 V, switched with the light sensor

## Pins in use

- 1 DGND — ground
- 2 CAM_D0_N — mipi
- 3 CAM_D0_P — mipi
- 4 DGND — ground
- 5 CAM_D1_N — mipi
- 6 CAM_D1_P — mipi
- 7 DGND — ground
- 8 CAM_C_N — mipi
- 9 CAM_C_P — mipi
- 10 DGND — ground
- 11 POWER_EN — logic, active high
- 12 LED_EN — logic, CSI LED line
- 13 SCL — logic, 3.3 V
- 14 SDA — logic, 3.3 V
- 15 +3.3V — power

## Connector

15-pin FFC, 1.0 mm pitch, to the Pi CSI socket. The PDF is the standard CSI pinout. The IR-cut motor and the IR LEDs need no wire of their own.
