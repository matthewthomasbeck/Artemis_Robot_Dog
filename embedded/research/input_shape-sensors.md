# input shape: sensors

Device facts: `devices.md`. Current policy vector: 34 floats in `mechanical/description/contract.yaml`.

The 50 Hz loop holds the latest sample when a sensor is slower.

| Source | Native rate | At 50 Hz |
|---|---|---|
| EduLite | 100 Hz | latest of two |
| IMU | 100 Hz, on SNAP | one |
| Feet | 32 Hz each | latest |
| TF-Luna | 100 Hz, on SNAP | one |
| LD19 | 10 Hz | hold up to five ticks |
| D430 | 30 Hz | latest frame |
| B003503 | 30 Hz | latest frame |
| MLX90640 | 8 Hz | hold up to six ticks |

## reduction candidates

| Sensor | Keep for gait | First cut |
|---|---|---|
| EduLite | 12 pos, 12 vel | already in the 34 |
| IMU | 3 acc, 3 gyro | already in the 34 |
| Feet | 4 volts | already in the 34 |
| TF-Luna | 1 range | optional |
| LD19 | 36 front bins, or 36 pooled minima | optional |
| D430 | 16×12 or 32×24 pooled minima | optional |
| MLX90640 | 8×6 pool, or leave out | optional |
| B003503 | leave out | operator / desktop |

## open

| Choice | Status |
|---|---|
| Which optional sensors enter the first IR | open |
| Depth pool size | open |
| LD19 full 360, front sector, or pooled | open |
| Foot contact bits | wait on `pressed_voltage` |
| Far value for a missing return | open |
