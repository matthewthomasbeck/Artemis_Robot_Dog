## onboard

This folder holds the C++ ROS 2 software for the Raspberry Pi 4B with 8GB of memory. The package name is `artemis_onboard`. The same nodes and topics run on the Pi and in Isaac Sim, so `simulation/` can stand in for the robot. The Pi reads the MLX90640 thermal camera and the Arducam B003503 and runs the gait adjustment model on the Intel NCS2 as fast as it can. A USB-to-CAN adapter on this Pi commands the 12 EDULITE05 closed-loop actuators. Sensor samples arrive as packets from `firmware/`, so the Pi spends its time on video, gait, and actuator commands.

Five processes run here: `pico_link`, `actuators`, `cameras`, `control`, and `gateway_link`. `robot_state_publisher` publishes TF from the URDF. Isaac Sim is the other TF source, and the two do not run together. In the Isaac check, only `control` starts. Isaac publishes the sensor topics and subscribes to the joint command. `gateway_link` pushes the regular camera stream and the sensor and actuator JSON to `gateway/`, and it accepts an operator command from `gateway/`. That command is not a joint target. Thermal and depth frames stay raw on this Pi. Camera fusion for the operator runs off this computer, on `gateway/` or on `inference/`.

## firmware

This folder holds the software for the Raspberry Pi Pico. The Pico listens to the TF-Luna single-point LiDAR, the ADS1115 with its four thin-film pressure sensors, and the MPU6050 IMU. It packs each round of samples into one SNAP and forwards each LD19 packet as its own LDP line. The MLX90640 is on the Pi, not on this board. The Pico's own clock keeps those sensors concurrent. The Linux scheduler on the Pi never samples them one at a time.

`src/main.cpp` brings up those four sensors, then answers `PING`, `STATUS`, `INIT`, `RATE`, and `STREAM`. Each tick it prints one `SNAP` line. Each LD19 packet is one `LDP` line. Command parsing is `src/protocol/line.cpp`. `SNAP` and `LDP` formatting is `src/protocol/snap.cpp`. The onboard LED is `src/pico_light.cpp`. The Pico does not speak ROS. It listens on USB serial and prints those lines. `pico_link` on the Pi is the ROS subscriber and publisher: `control` publishes the master rate on `/artemis/pico/rate`, `pico_link` writes `RATE <hz>` and `STREAM ON` to the Pico, and the same node turns each `SNAP` and `LDP` into the sensor topics. The contract figure for that rate is 50 Hz, so the running command is `RATE 50`. Until a `RATE` arrives, the Pico stays on its own clock and `pico_link` does not tell it to stream. Build, flash, and the serial lines are in `firmware/README.md`.

IMU init reads one sample and requires the total acceleration to sit between 0.5 g and 1.5 g. If the dog is tilted or being handled at boot, the IMU is marked `Error` and the loop skips it until `INIT`. Keep the board still while the Pico starts, or send `INIT` after it is still. The Artemis Pico is running this image. `STATUS` reports `imu`, `ads1115`, `tfluna`, and `ld19`. `STREAM ON` prints `SNAP` and `LDP` lines. The green LED double-flashes at 40 cycles per minute while the image runs.

## devices

These are the devices `onboard/` and `firmware/` run on, read, or command. Sensor records, native rates, and the first reduction toward the NCS2 observation live in `research/input_shape-sensors.md`. Action rate is the device's own rate. Input shape is the call that commands it. Output shape is the value that call returns to the loop, then the bytes or message the Pi or the Pico actually emits.

- Raspberry Pi 4 Model B, 8 GB. `onboard/` runs on this board.

  Action rate: none. This board is the computer. The nodes on it keep the rates below.

  Input shape: none. No driver takes a command for the board.

  Output shape: none from a board driver. Each node below publishes its own message.

- Intel Neural Compute Stick 2 (NCSM2485.DK). USB device on the Pi. The gait adjustment model runs here.

  Action rate: as fast as the stick finishes an infer, once every model input has a sample. `control` still owns the gait loop.

  Input shape: `std_msgs/Float32MultiArray` on `/artemis/ncs2/in/<port>`, one topic per compiled IR input. A one-input model also accepts `/artemis/ncs2/input`. The data length must match that port's shape. Shapes and element types come from the IR, so a new model does not rewrite the driver.

  Output shape: `std_msgs/Float32MultiArray` on `/artemis/ncs2/out/<port>`, one topic per compiled IR output. A one-output model also publishes `/artemis/ncs2/output`. `/artemis/ncs2/io` lists each port's name, type, shape, and topic after the model loads.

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

## relationships

`onboard/` sends camera frames through `gateway/` when model(s) run on the desktop, and `inference/` returns those results the same way. The gait adjustment model stays on the Intel NCS2 inside `onboard/`'s control process. `gateway_link` gives `gateway/` the regular camera stream and the sensor and actuator JSON. Thermal and depth frames travel that same local path as raw pictures. Fusion of the regular camera, the thermal camera, and the depth camera stays off this Pi, on `gateway/` or on `inference/`. `gateway/` sends the regular camera stream and the JSON on to `cloud/backend/`, and `cloud/frontend/` shows them. A command from that person arrives along `cloud/frontend/` to `cloud/backend/` to `gateway/` to `onboard/`, which drives the actuators over CAN. A command whose target is `inference/` stops at the desktop. `firmware/` keeps feeding `onboard/` the sensor packets those commands and the gait model rely on. `simulation/` connects through Isaac Sim's ROS 2 bridge to the same topics, so a simulated dog and the Pi present one graph.
