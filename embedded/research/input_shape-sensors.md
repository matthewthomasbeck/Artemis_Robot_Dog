# input shape: sensors

This note is the first pass at the observation the gait model on the Intel NCS2 will read. The loop on the Pi is 50 Hz (`control_hz` and `snap_hz` in `mechanical/description/contract.yaml`). The stick loads one OpenVINO IR as an `.xml` plus `.bin` pair, with a fixed input shape. A sample that is larger than that shape, or slower than the loop, has to be reduced and held before it becomes a `Float32MultiArray` on `/artemis/ncs2/in/<port>`.

The device records below are the ones that used to sit in `../README.md`. Each record is the native call and the native return. The reduction under each record is a candidate for that 50 Hz tensor. Training in `simulation/` has to emit the same reduced layout, or the IR sees a different dog.

The stair policy in `mechanical/description/contract.yaml` currently reads 34 floats, in this order: 12 joint positions, 12 joint velocities, 3 base linear accelerations, 3 base angular velocities, and 4 foot voltages. Thermal, depth, the regular camera, the LD19, and the TF-Luna are marked `in_policy: false`. Those five are the ones that need a reduction before they can join the tensor at a useful rate.

## budget

The NCS2 is a Myriad X with about 1 TOPS at 16-bit float and about 400 MB left for a network after the IR load. The driver converts ROS `float32` to the model's own type (`f32`, `f16`, `i32`, `u8`) and infers when every input has a sample, using the latest values. Dynamic shapes are rejected.

A 34-float MLP is a small load for that stick. A few hundred to a few thousand floats is still a vector the stick can take at 50 Hz if the network stays an MLP or a small CNN. A full 848×480 depth frame is 407,040 samples. A full 1280×720 RGB frame is 2,764,800 samples. Those two frames are the ones a dumbing-down layer has to shrink.

Rates that do not match 50 Hz are held at the latest reduced sample:

| Source | Native rate | Samples per 50 Hz tick |
|---|---|---|
| EduLite feedback | 100 Hz | latest of two |
| IMU | 100 Hz, copied onto the 50 Hz SNAP | one |
| FSR402 via ADS1115 | 32 Hz each | latest, often the previous conversion |
| TF-Luna | 100 Hz, copied onto SNAP | one |
| LD19 | 10 Hz per revolution | latest scan, five ticks old at worst |
| D430 | 30 Hz | latest frame, one or two ticks old |
| B003503 | 30 Hz | latest frame |
| MLX90640 | 8 Hz | latest frame, up to six ticks old |

The reduction layer runs on the Pi, in front of the NCS2. The stick sees only the reduced tensor.

## EduLite 05, twelve

RobStride EduLite 05, twelve. CAN actuators behind the CANable. Joint feedback is the proprioception the current policy already reads.

Action rate: 100 Hz for the published feedback. A new position is written when `/artemis/joint_command` arrives, which is not on this driver's clock.

Input shape: a `sensor_msgs/JointState` of joint names and positions in radians. No names and 12 positions means the contracted order: FL hip, thigh, calf, then FR, RL, RR. The driver stores `JointTarget {index, position_rad}`. The first command for a motor writes run mode 1, then `loc_ref` (`0x7016`) as a little-endian float in radians, then enable. Later commands write `loc_ref` only. Each of those is an extended 8-byte CAN frame, host id `0xAA`, motor id in the low byte of the request id, motor ids 1 through 12.

Output shape: `Feedback` of `motor_id`, `position_rad`, `velocity_rad_s`, `torque_nm`, `temp_c`, `faults`, and `mode`. The Pi publishes `sensor_msgs/JointState` at 100 Hz with name, position in radians, velocity in rad/s, and effort in N·m, and a joint with no feedback yet is left out. The motor's own frame is type 2, 8 bytes: angle as a big-endian uint16 over ±4π, velocity as a big-endian uint16 over ±88 rad/s, torque as a big-endian uint16 over ±34 N·m, and temperature as a big-endian uint16 in tenths of a degree C.

Reduction: keep the 12 positions and 12 velocities the contract already names. That is 24 floats. Torque, temperature, faults, and mode stay off the gait tensor unless a later policy needs a stall or a hot motor. A missing joint is omitted from `/artemis/joint_states` today; the tensor still wants 12 values, so a missing motor has to become a held last sample or a fault flag in the state machine.

## MPU-6050

HiLetgo GY-521. MPU-6050 IMU module on the Pico.

Action rate: 100 Hz. The chip is divided down from its 1 kHz clock (`SMPLRT_DIV` 9) with a 44 Hz digital low-pass. `main` copies the latest sample onto the Pico tick.

Input shape: `imu::read` takes a `Sample` to fill. The call has no command. Init writes the wake-up, the 44 Hz filter, ±8 g, ±1000 °/s, and the 100 Hz divider. I2C address `0x68` with AD0 at ground. Init then reads one sample and fails if the total acceleration is outside 0.5 g to 1.5 g, so the board wants to be still at boot.

Output shape: `Sample` of seven floats, `ax_g ay_g az_g gx_dps gy_dps gz_dps temp_c`. The Pico prints those seven in `SNAP`. The Pi publishes them in `sensor_msgs/Imu` as m/s² (g times 9.81) and rad/s. The module's read is 14 bytes from register `0x3B`: six big-endian int16 pairs, accelerometer, temperature, then gyroscope. Accelerometer scale is 4096 counts per g. Gyroscope scale is 32.8 counts per °/s. Temperature in °C is the count divided by 340, plus 36.53.

Reduction: keep the six motion floats the contract already names, `base_lin_acc` and `base_ang_vel`. Temperature stays off the gait tensor. The published message has no orientation (`orientation_covariance` is -1). A later policy that wants roll and pitch has to estimate them on the Pi from the same six floats, then add those two or three numbers to the tensor.

## FSR402 and ADS1115

Texas Instruments ADS1115. ADC on the Pico. Cunyuer FSR402, four. Force sensors on the ADS1115 inputs.

ADS1115 action rate: 32 Hz on each input. The converter runs at 128 samples per second, and the four inputs share that rate. One `read` finishes one input. `main` drains that `read` on every pass, so `RATE 50` sets the SNAP print rate and does not set the foot sample rate.

ADS1115 input shape: `ads1115::read` takes a `Sample` to fill. The call names no channel; the driver walks AIN0, AIN1, AIN2, AIN3. Init programs single-shot, ±4.096 V, 128 SPS, address `0x48` with ADDR at ground.

ADS1115 output shape: `Sample` of `float volts[4]` and `int mask`. A set bit in `mask` is an input that finished since the previous `SNAP`. A missed read keeps the old voltage. The Pico prints `v0 v1 v2 v3 mask` in `SNAP`. The Pi publishes the four voltages as `std_msgs/Float64MultiArray` and does not publish `mask`. The converter's register is one big-endian int16. Volts are that count times 4.096 / 32768.

FSR402 action rate: 32 Hz each, the ADS1115 channel rate. These sensors have no driver and no clock of their own.

FSR402 input shape: none. Nothing writes to a sensor. Pico 3.3 V feeds one tail, the other tail meets a 10 kΩ to ground, and that junction is the ADS1115 input.

FSR402 output shape: the voltage already in `ads1115::Sample::volts`. `volts[0]` through `volts[3]` are AIN0 through AIN3, soldered FL, FR, RL, RR. The Pico and the Pi carry those volts as the ADS1115 output above. The sensor itself is a resistance that falls as force rises, from 0 g to 10 kg. The unloaded resistance is unstated, so the loop never sees ohms.

Reduction: keep the four voltages the contract already names. That is 4 floats. The listing states ±10%, and the part is a contact sensor. A later layer can threshold each voltage into a contact bit, which is 4 more floats or 4 bits packed beside the volts. `pressed_voltage` in the contract is still null, so a threshold waits on a measured press. `mask` is useful for knowing a foot sample is stale; the Pi currently drops it.

## TF-Luna

Benewake TF-Luna. Single-point LiDAR on the Pico.

Action rate: 100 Hz.

Input shape: `tfluna::poll` takes a `Sample` to fill. The call has no command. The link is UART1, GP9, 115200, receive only.

Output shape: `Sample` of `dist_cm` (int, −1 until a frame parses), `strength` (int), and `temp_c` (float). The Pico copies those three into `SNAP`. The module's frame is 9 bytes at 100 Hz: `0x59 0x59`, distance in centimetres as a little-endian uint16, strength as a little-endian uint16, temperature as a little-endian uint16, and a checksum. Temperature in °C is that count divided by 8, minus 256. The Pi publishes `sensor_msgs/Range` in metres when `dist_cm` is 0 or more.

Reduction: one range in metres is already a single float. Strength can ride beside it as a confidence, or a weak return can become a held last range. Temperature stays off the gait tensor. `range_min_m` and `range_max_m` in the contract are still null. This sensor looks along one axis. It is a cheap stair or obstacle cue if the mount points it at the next tread, and it adds almost nothing to the NCS2 load.

## LD19

LDROBOT LD19. Spinning LiDAR on the Pico.

Action rate: 10 Hz for one revolution. Packets are 490 Hz, from 230400 baud and a 47-byte frame.

Input shape: `ld19::poll` takes a `Packet` to fill. The call has no command. The link is UART0, GP1, 230400, receive only. The PWM pin is tied to ground, which holds the head at 10 Hz.

Output shape: `Packet` of `uint8_t raw[47]` and `valid`. The Pico prints each packet as `LDP` with those 47 bytes in hex. The Pi driver decodes one packet to 12 points (`angle_cdeg`, `dist_mm`, `intensity`) and publishes one `sensor_msgs/LaserScan` per revolution: 360 bins, range in metres, intensity beside it. On the wire the packet starts `0x54 0x2C`, holds those 12 points, and ends with a CRC-8 over the first 46 bytes.

Reduction: 360 ranges is a 360-float vector, already small enough for an MLP. A first cut can keep a front sector only, for example 36 bins over the forward 90°, or pool every 10 bins into 36 minima around the dog. Intensity can stay off the gait tensor. A bin with no return has to become a fixed far value, the same value training uses. `front_deg` and `clockwise` in the contract are still null, so the bin that faces the nose is unmeasured. The scan is 10 Hz, so the 50 Hz loop holds one scan across five ticks.

## MLX90640

Melexis MLX90640ESF-BAA-000-TU. Thermal camera on the Pi I2C header.

Action rate: 8 Hz. That is one subpage. A stored frame is 32×24, and each pixel is at most one subpage old.

Input shape: `open` takes I2C bus 1, address `0x33`, refresh code 4 (8 Hz), and emissivity 0.95. `read` takes an error string and no frame command.

Output shape: `temperatures()` is `float[768]` in °C, row-major 32×24, plus ambient °C, supply volts, and the subpage index. The Pi publishes `sensor_msgs/Image` `mono16`, 32×24, little-endian tenths of a degree C, after both subpages have arrived once. The chip's read is 834 big-endian uint16 words on I2C (768 pixels, auxiliary data, the control register, and the subpage bit), chess mode.

Reduction: 768 temperatures is already a small image, the same pixel count as a 32×24 depth crop. A first gait tensor can leave thermal out, which is what the contract does today. A later tensor can take the full 32×24 as floats in °C, or pool to 8×6 (48 values) if the policy only needs a warm body or a hot motor in view. Ambient can ride as one extra float. The frame is 8 Hz, so the 50 Hz loop holds one image across about six ticks. 16 Hz is available after the Pi I2C clock is 400 kHz.

## RealSense D430

Intel RealSense Depth Module D430 with a Vision Processor D4 board. Depth camera on USB. This is the stair camera.

Action rate: 30 Hz.

Input shape: the librealsense stream request is depth, 848×480, `Z16`, 30 Hz, infrared projector on. The wait for the next frameset carries no image.

Output shape: an `rs2::depth_frame` of `Z16` counts. The driver copies that to packed little-endian uint16 millimetres, one per pixel, and 0 stays 0 for no return. The Pi publishes `sensor_msgs/Image` `16UC1`, 848×480. The D4 board's USB payload is those `Z16` counts; metres per count is the depth scale the device reports.

Native size: 848×480 = 407,040 millimetre samples, about 814 kB per frame, 30 times a second. Field of view is 87° by 58°. Closest return at this mode is 195 mm. Far end is about 10 m. The published node does not clip either one.

Reduction: this is the sensor that needs a dumbing-down layer. The published 848×480 frame stays on `/artemis/depth/image` for logging, gateway, and any desktop model. The gait tensor takes a smaller picture derived from that frame. Candidate layouts, from coarsest to finest:

| Layout | Samples | What it keeps |
|---|---|---|
| Front range, one number | 1 | nearest valid millimetre in a centre window |
| 8×6 pooled minima | 48 | coarse occupancy of the field |
| 16×12 pooled minima | 192 | a stair edge as a few rows |
| 32×24 pooled minima | 768 | same pixel count as the thermal camera |
| 42×24, 20× downsample | 1,008 | still a small CNN or a wide MLP |
| 84×48, 10× downsample | 4,032 | a small depth CNN |
| Height samples under the feet | tens to hundreds | a local elevation grid in the body frame |

Pooling by minimum keeps a close riser that a mean would wash out. A 0 (no return) has to become a fixed far value before the pool, the same value training uses. Clip to a working range, for example 0.2 m to 3 m for stairs, then scale to 0..1 so the IR sees a stable float. The 30 Hz frame is held across the 50 Hz ticks.

A 16×12 or 32×24 depth picture is the first size worth training against. It is detailed enough to show a tread and a riser in front of the dog, and small enough that the NCS2 can finish an infer inside the 20 ms tick with room left for the rest of the observation. The full 848×480 frame belongs to a later check, after a reduced policy already walks.

The D430 has no RGB sensor. Colour, if the policy wants it, comes from the B003503.

## Arducam B003503

Arducam B003503. CSI camera on the Pi. The sensor is the OmniVision OV5647.

Action rate: 30 Hz.

Input shape: `startVideo` takes a `VideoSettings`: 1280×720, 30 Hz, sensor mode 1296×972, autofocus off, rotation off. The loop then calls `nextVideoFrame` with a timeout and a callback, and that call carries no picture. A still calls `captureStill` with a `StillSettings` (drop 4 frames, then one 2592×1944 picture).

Output shape: a `Frame`. Its `YuvImage` is YUV 4:2:0, full-range BT.601, 1280×720, plus `timestamp_ns` and `sequence`. The Pi publishes `sensor_msgs/Image` `rgb8` at 1280×720 and a JPEG of that frame. A still goes out as a 2592×1944 JPEG. The OV5647's own pixels stop at the Pi ISP; this driver reads the YUV the ISP writes.

Native size: 1280×720×3 = 2,764,800 samples. Horizontal field is 100°.

Reduction: this camera is the operator stream and the desktop `inference/` path. A gait tensor on the NCS2 can leave it out. If a later policy needs colour, the same pooling as depth applies: grey, then 32×24 or 16×12, which is 768 or 192 floats. A 32×24 RGB crop is 2,304 floats. The published 1280×720 frame stays on `/artemis/camera/image`.

## packed observation, first candidate

One flat `float32` vector, latest reduced samples, 50 Hz:

1. `joint_pos` 12
2. `joint_vel` 12
3. `base_lin_acc` 3
4. `base_ang_vel` 3
5. `foot_voltage` 4
6. TF-Luna range 1, optional
7. LD19 front sector, 36 ranges, optional
8. D430 pooled depth, 16×12 = 192, optional
9. MLX90640 pooled thermal, 8×6 = 48, optional

Items 1 through 5 are the current 34-float policy. Items 6 through 9 are the first additions that stay inside a few hundred floats. The command vector from the operator is a separate input and lives in `input_shape-command_vector.md`. The IR input shape is the length of this vector, or two ports if the command stays its own tensor.

Open, and waiting on a choice:

- Which of items 6 through 9 enter the first IR.
- Depth pool size: 16×12, 32×24, or a body-frame height grid.
- LD19: full 360, a front sector, or pooled minima.
- Whether foot contact bits join the four voltages.
- The far value written for a missing depth, lidar, or range return.
- Whether thermal and colour stay off the gait model and stay on the operator and desktop paths.
