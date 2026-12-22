## onboard

This folder holds the C++ ROS 2 software for the Raspberry Pi 4B with 8GB of memory. The package name is `artemis_onboard`. The same nodes and topics run on the Pi and in Isaac Sim, so `simulation/` can stand in for the robot. The Pi reads the MLX90640 thermal camera and the Arducam B003503 and runs the gait adjustment model on the Intel NCS2 as fast as it can. A USB-to-CAN adapter on this Pi commands the 12 EDULITE05 closed-loop actuators. Sensor samples arrive as packets from `firmware/`, so the Pi spends its time on video, gait, and actuator commands.

Five processes run here: `pico_link`, `actuators`, `cameras`, `control`, and `gateway_link`. `robot_state_publisher` publishes TF from the URDF. Isaac Sim is the other TF source, and the two do not run together. In the Isaac check, only `control` starts. Isaac publishes the sensor topics and subscribes to the joint command. `gateway_link` pushes the regular camera stream and the sensor and actuator JSON to `gateway/`, and it accepts an operator command from `gateway/`. That command is not a joint target.

## firmware

This folder holds the software for the Raspberry Pi Pico. The Pico listens to the TF-Luna single-point LiDAR, the ADS1115 with its four thin-film pressure sensors, and the MPU6050 IMU. It packs each round of samples into one SNAP and forwards each LD19 packet as its own LDP line. The MLX90640 is on the Pi, not on this board. The Pico's own clock keeps those sensors concurrent. The Linux scheduler on the Pi never samples them one at a time.

`src/main.cpp` brings up those four sensors, then answers `PING`, `STATUS`, `INIT`, `RATE`, and `STREAM`. Each tick it prints one `SNAP` line. Each LD19 packet is one `LDP` line. Command parsing is `src/protocol/line.cpp`. `SNAP` and `LDP` formatting is `src/protocol/snap.cpp`. The onboard LED is `src/pico_light.cpp`. The Pico does not speak ROS. It listens on USB serial and prints those lines. `pico_link` on the Pi is the ROS subscriber and publisher: `control` publishes the master rate on `/artemis/pico/rate`, `pico_link` writes `RATE <hz>` and `STREAM ON` to the Pico, and the same node turns each `SNAP` and `LDP` into the sensor topics. The contract figure for that rate is 50 Hz, so the running command is `RATE 50`. Until a `RATE` arrives, the Pico stays on its own clock and `pico_link` does not tell it to stream. Build, flash, and the serial lines are in `firmware/README.md`.

IMU init reads one sample and requires the total acceleration to sit between 0.5 g and 1.5 g. If the dog is tilted or being handled at boot, the IMU is marked `Error` and the loop skips it until `INIT`. Keep the board still while the Pico starts, or send `INIT` after it is still. The Artemis Pico is running this image. `STATUS` reports `imu`, `ads1115`, `tfluna`, and `ld19`. `STREAM ON` prints `SNAP` and `LDP` lines. The green LED double-flashes at 40 cycles per minute while the image runs.

## devices

These are the devices `onboard/` and `firmware/` run on, read, or command. Action rate is the device's own rate. Input shape is the call that commands it. Output shape is the value that call returns to the loop, then the bytes or message the Pi or the Pico actually emits.

- Raspberry Pi 4 Model B, 8 GB. `onboard/` runs on this board.

  Action rate: none. This board is the computer. The nodes on it keep the rates below.

  Input shape: none. No driver takes a command for the board.

  Output shape: none from a board driver. Each node below publishes its own message.

- Intel Neural Compute Stick 2 (NCSM2485.DK). USB device on the Pi. The gait adjustment model runs here.

  Action rate: as fast as the stick finishes an infer, once every model input has a sample. `control` still owns the gait loop.

  Input shape: `std_msgs/Float32MultiArray` on `/artemis/ncs2/in/<port>`, one topic per compiled IR input. A one-input model also accepts `/artemis/ncs2/input`. The data length must match that port's shape. Shapes and element types come from the IR, so a new model does not rewrite the driver.

  Output shape: `std_msgs/Float32MultiArray` on `/artemis/ncs2/out/<port>`, one topic per compiled IR output. A one-output model also publishes `/artemis/ncs2/output`. `/artemis/ncs2/io` lists each port's name, type, shape, and topic after the model loads.

- Arducam B003503. CSI camera on the Pi. The sensor is the OmniVision OV5647.

  Action rate: 30 Hz.

  Input shape: `startVideo` takes a `VideoSettings`: 1280×720, 30 Hz, sensor mode 1296×972, autofocus off, rotation off. The loop then calls `nextVideoFrame` with a timeout and a callback, and that call carries no picture. A still calls `captureStill` with a `StillSettings` (drop 4 frames, then one 2592×1944 picture).

  Output shape: a `Frame`. Its `YuvImage` is YUV 4:2:0, full-range BT.601, 1280×720, plus `timestamp_ns` and `sequence`. The Pi publishes `sensor_msgs/Image` `rgb8` at 1280×720 and a JPEG of that frame. A still goes out as a 2592×1944 JPEG. The OV5647's own pixels stop at the Pi ISP; this driver reads the YUV the ISP writes.

- Melexis MLX90640ESF-BAA-000-TU. Thermal camera on the Pi I2C header.

  Action rate: 8 Hz. That is one subpage. A stored frame is 32×24, and each pixel is at most one subpage old.

  Input shape: `open` takes I2C bus 1, address `0x33`, refresh code 4 (8 Hz), and emissivity 0.95. `read` takes an error string and no frame command.

  Output shape: `temperatures()` is `float[768]` in °C, row-major 32×24, plus ambient °C, supply volts, and the subpage index. The Pi publishes `sensor_msgs/Image` `mono16`, 32×24, little-endian tenths of a degree C, after both subpages have arrived once. The chip's read is 834 big-endian uint16 words on I2C (768 pixels, auxiliary data, the control register, and the subpage bit), chess mode.

- Intel RealSense Depth Module D430 with a Vision Processor D4 board. Depth camera on USB.

  Action rate: 30 Hz.

  Input shape: the librealsense stream request is depth, 848×480, `Z16`, 30 Hz, infrared projector on. The wait for the next frameset carries no image.

  Output shape: an `rs2::depth_frame` of `Z16` counts. The driver copies that to packed little-endian uint16 millimetres, one per pixel, and 0 stays 0 for no return. The Pi publishes `sensor_msgs/Image` `16UC1`, 848×480. The D4 board's USB payload is those `Z16` counts; metres per count is the depth scale the device reports.

- MKS CANable 2.0 Pro. USB-to-CAN adapter on the Pi.

  Action rate: none. The bus is 1 Mbit/s. Frames leave when a motor command is written and arrive when a motor answers.

  Input shape: `write` takes a `CanFrame`: `uint32_t id`, `uint8_t len`, `uint8_t data[8]`, and flags for extended, remote, and error. `open` takes the interface name `can0`. The host sets the bitrate before launch; this driver does not.

  Output shape: `read` fills that same `CanFrame`. The adapter on the Artemis Pi currently runs stock CANable2 firmware and appears as USB serial. The host creates `can0` with `slcand`, or with candlelight firmware on `gs_usb`.

- RobStride EduLite 05, twelve. CAN actuators behind the CANable.

  Action rate: 100 Hz for the published feedback. A new position is written when `/artemis/joint_command` arrives, which is not on this driver's clock.

  Input shape: a `sensor_msgs/JointState` of joint names and positions in radians. No names and 12 positions means the contracted order: FL hip, thigh, calf, then FR, RL, RR. The driver stores `JointTarget {index, position_rad}`. The first command for a motor writes run mode 1, then `loc_ref` (`0x7016`) as a little-endian float in radians, then enable. Later commands write `loc_ref` only. Each of those is an extended 8-byte CAN frame, host id `0xAA`, motor id in the low byte of the request id, motor ids 1 through 12.

  Output shape: `Feedback` of `motor_id`, `position_rad`, `velocity_rad_s`, `torque_nm`, `temp_c`, `faults`, and `mode`. The Pi publishes `sensor_msgs/JointState` at 100 Hz with name, position in radians, velocity in rad/s, and effort in N·m, and a joint with no feedback yet is left out. The motor's own frame is type 2, 8 bytes: angle as a big-endian uint16 over ±4π, velocity as a big-endian uint16 over ±88 rad/s, torque as a big-endian uint16 over ±34 N·m, and temperature as a big-endian uint16 in tenths of a degree C.

- Raspberry Pi Pico. `firmware/` runs on this board.

  Action rate: the `RATE` the Pi sends, and the contract figure for that command is 50 Hz. Before a `RATE` arrives, the Pico transmits at 490 Hz, the LD19 packet rate.

  Input shape: `std_msgs/UInt16` on `/artemis/pico/rate`. The driver writes `RATE <hz>\n` for 1 to 2000 Hz, then `STREAM ON\n`. The firmware also accepts `RATE AUTO`, `STREAM OFF`, `PING`, `STATUS`, and `INIT`. The running node sends the rate and `STREAM ON`.

  Output shape: the Pico prints one `SNAP` line per tick and one `LDP` line per LD19 packet. `SNAP` is `ms seq ax_g ay_g az_g gx_dps gy_dps gz_dps temp_c v0 v1 v2 v3 mask dist_cm strength tfl_temp_c`. `LDP` is `ms` plus 94 hex characters. The onboard LED on GP25 double-flashes at 40 cycles per minute. The Pi driver turns one `SNAP` into a `sensor_msgs/Imu` (m/s² and rad/s), a `std_msgs/Float64MultiArray` of the four voltages, and a `sensor_msgs/Range` in metres when `dist_cm` is 0 or more. One finished LD19 revolution becomes a 360-bin `sensor_msgs/LaserScan`.

- Benewake TF-Luna. Single-point LiDAR on the Pico.

  Action rate: 100 Hz.

  Input shape: `tfluna::poll` takes a `Sample` to fill. The call has no command. The link is UART1, GP9, 115200, receive only.

  Output shape: `Sample` of `dist_cm` (int, −1 until a frame parses), `strength` (int), and `temp_c` (float). The Pico copies those three into `SNAP`. The module's frame is 9 bytes at 100 Hz: `0x59 0x59`, distance in centimetres as a little-endian uint16, strength as a little-endian uint16, temperature as a little-endian uint16, and a checksum. Temperature in °C is that count divided by 8, minus 256.

- LDROBOT LD19. Spinning LiDAR on the Pico.

  Action rate: 10 Hz for one revolution. Packets are 490 Hz, from 230400 baud and a 47-byte frame.

  Input shape: `ld19::poll` takes a `Packet` to fill. The call has no command. The link is UART0, GP1, 230400, receive only. The PWM pin is tied to ground, which holds the head at 10 Hz.

  Output shape: `Packet` of `uint8_t raw[47]` and `valid`. The Pico prints each packet as `LDP` with those 47 bytes in hex. The Pi driver decodes one packet to 12 points (`angle_cdeg`, `dist_mm`, `intensity`) and publishes one `sensor_msgs/LaserScan` per revolution: 360 bins, range in metres, intensity beside it. On the wire the packet starts `0x54 0x2C`, holds those 12 points, and ends with a CRC-8 over the first 46 bytes.

- HiLetgo GY-521. MPU-6050 IMU module on the Pico.

  Action rate: 100 Hz. The chip is divided down from its 1 kHz clock (`SMPLRT_DIV` 9) with a 44 Hz digital low-pass. `main` copies the latest sample onto the Pico tick.

  Input shape: `imu::read` takes a `Sample` to fill. The call has no command. Init writes the wake-up, the 44 Hz filter, ±8 g, ±1000 °/s, and the 100 Hz divider. I2C address `0x68` with AD0 at ground. Init then reads one sample and fails if the total acceleration is outside 0.5 g to 1.5 g, so the board wants to be still at boot.

  Output shape: `Sample` of seven floats, `ax_g ay_g az_g gx_dps gy_dps gz_dps temp_c`. The Pico prints those seven in `SNAP`. The Pi publishes them in `sensor_msgs/Imu` as m/s² (g times 9.81) and rad/s. The module's read is 14 bytes from register `0x3B`: six big-endian int16 pairs, accelerometer, temperature, then gyroscope. Accelerometer scale is 4096 counts per g. Gyroscope scale is 32.8 counts per °/s. Temperature in °C is the count divided by 340, plus 36.53.

- Texas Instruments ADS1115. ADC on the Pico.

  Action rate: 32 Hz on each input. The converter runs at 128 samples per second, and the four inputs share that rate. One `read` finishes one input. `main` drains that `read` on every pass, so `RATE 50` sets the SNAP print rate and does not set the foot sample rate.

  Input shape: `ads1115::read` takes a `Sample` to fill. The call names no channel; the driver walks AIN0, AIN1, AIN2, AIN3. Init programs single-shot, ±4.096 V, 128 SPS, address `0x48` with ADDR at ground.

  Output shape: `Sample` of `float volts[4]` and `int mask`. A set bit in `mask` is an input that finished since the previous `SNAP`. A missed read keeps the old voltage. The Pico prints `v0 v1 v2 v3 mask` in `SNAP`. The Pi publishes the four voltages as `std_msgs/Float64MultiArray` and does not publish `mask`. The converter's register is one big-endian int16. Volts are that count times 4.096 / 32768.

- Cunyuer FSR402, four. Force sensors on the ADS1115 inputs.

  Action rate: 32 Hz each, the ADS1115 channel rate. These sensors have no driver and no clock of their own.

  Input shape: none. Nothing writes to a sensor. Pico 3.3 V feeds one tail, the other tail meets a 10 kΩ to ground, and that junction is the ADS1115 input.

  Output shape: the voltage already in `ads1115::Sample::volts`. `volts[0]` through `volts[3]` are AIN0 through AIN3, soldered FL, FR, RL, RR. The Pico and the Pi carry those volts as the ADS1115 output above. The sensor itself is a resistance that falls as force rises, from 0 g to 10 kg. The unloaded resistance is unstated, so the loop never sees ohms.

## relationships

`onboard/` sends camera frames through `gateway/` when model(s) run on the desktop, and `inference/` returns those results the same way. The gait adjustment model stays on the Intel NCS2 inside `onboard/`'s control process. `gateway_link` gives `gateway/` the regular camera stream and the sensor and actuator JSON. `gateway/` sends both on to `cloud/backend/`, and `cloud/frontend/` shows them. A command from that person arrives along `cloud/frontend/` to `cloud/backend/` to `gateway/` to `onboard/`, which drives the actuators over CAN. A command whose target is `inference/` stops at the desktop. `firmware/` keeps feeding `onboard/` the sensor packets those commands and the gait model rely on. `simulation/` connects through Isaac Sim's ROS 2 bridge to the same topics, so a simulated dog and the Pi present one graph.
