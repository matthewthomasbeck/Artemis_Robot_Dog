## processes

`pico_link`, `actuators`, `cameras`, and `control` are the ROS 2 graph in `../README.md`. `gateway_link` is the fifth process. It pushes the regular camera stream and the sensor and actuator JSON to `gateway/stream/`, and it accepts an operator command from that program. The command is not a joint target. Thermal and depth frames leave this Pi as the raw images the drivers publish. Camera fusion for the operator runs off this computer, on `gateway/` or on `inference/`. `actuators` still owns CAN. The EduLite driver commands those motors on `can0`. `control` still owns the gait model.

## workspace

`src/` is a ROS 2 Jazzy workspace. Raspberry Pi OS is Debian 12, and Jazzy has no packages for it, so the packages build in `docker/`. The image is `ros:jazzy-ros-base` (Ubuntu 24.04), the same arrangement as Prowl's `edge/docker`. It installs `libcamera-dev` and `libturbojpeg0-dev`, and it builds librealsense 2.56.5 with the userspace USB backend. The D430 is reached through libusb, so the Pi kernel does not need the RealSense patches. The image also installs the OpenVINO 2022.3.2 ARM64 runtime, the last release with the `MYRIAD` plugin for the NCS2. The MLX90640 package uses `/dev/i2c-1` only. The Pi's I2C clock wants to be 400 kHz (`dtparam=i2c_arm_baudrate=400000` in `/boot/firmware/config.txt`); at the default 100 kHz an 8 Hz frame read overlaps the next subpage. `build/`, `install/`, and `log/` stay out of git.

Run the commands below from `embedded/onboard` on the Pi. `docker/dev.sh image` builds the image. The first build is slow because librealsense is compiled then. `docker/dev.sh up` starts the container on the host network and passes through `/dev/i2c-1`, the Pico USB serial port, the camera nodes, and USB for the D430 and the NCS2. The RealSense USB permission rule from `docker/99-realsense-libusb.rules` is already on the Artemis Pi. The NCS2 rule is `docker/97-myriad-usbboot.rules`. Host Python already lists `MYRIAD`, so that stick is already permitted on this Pi. After an image rebuild, recreate the container so it picks up the new runtime:

```bash
docker/dev.sh down
docker/dev.sh image
docker/dev.sh up
```

The CANable on that Pi currently runs the stock CANable2 firmware, USB id `16d0:117e`, and shows up as USB serial. On this boot the Pico is `/dev/ttyACM0` and the CANable is `/dev/ttyACM1`. `can0` appears only after one of the two host steps below. The EduLite driver opens SocketCAN `can0` and does not talk to the adapter itself.

Keep the stock firmware and create `can0` with `slcand`. `-s8` is 1 Mbit/s. Use the CANable by-id path so a rename of `ttyACM1` cannot take the Pico port:

```bash
sudo apt install -y can-utils
sudo slcand -o -c -s8 /dev/serial/by-id/usb-Openlight_Labs_CANable2_* can0
sudo ip link set can0 up
```

Or flash candlelight firmware that supports this CANable 2.0 Pro, then bring the native interface up:

```bash
ip link set can0 up type can bitrate 1000000
```

```bash
docker/dev.sh image
docker/dev.sh up
docker/dev.sh colcon build --packages-select artemis_b003503_driver artemis_mlx90640_driver artemis_d430_driver artemis_edulite_driver artemis_pico_driver artemis_ncs2_driver
docker/dev.sh colcon test --packages-select artemis_b003503_driver artemis_mlx90640_driver artemis_d430_driver artemis_edulite_driver artemis_pico_driver artemis_ncs2_driver
docker/dev.sh ros2 launch artemis_b003503_driver b003503_driver.launch.py
docker/dev.sh ros2 launch artemis_mlx90640_driver mlx90640_driver.launch.py
docker/dev.sh ros2 launch artemis_d430_driver d430_driver.launch.py
docker/dev.sh ros2 launch artemis_edulite_driver edulite_driver.launch.py
docker/dev.sh ros2 launch artemis_pico_driver pico_link.launch.py
docker/dev.sh ros2 launch artemis_ncs2_driver ncs2_driver.launch.py
```

`docker/dev.sh shell` is a shell in the container. `docker/dev.sh down` removes it. The workspace is mounted at `/ws`, so ROS logs written under `/ws/log` are `embedded/onboard/log` on the Pi. `docker logs artemis-onboard-dev` only shows the container's idle process. A node launched with `docker/dev.sh ros2 launch` prints to that terminal.

`artemis-onboard.service` starts that container on boot. It is already enabled on the Artemis Pi. It waits up to 30 s for `/dev/i2c-1` and `/dev/ttyACM0`, recreates the container so the `/dev` nodes match this boot, and runs `docker/dev.sh up`. It starts the container only. The driver nodes stay off until the later list below is done. To install the unit again:

```bash
sudo cp artemis-onboard.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable --now artemis-onboard.service
```

## drivers

`src/artemis_b003503_driver` reads the Arducam B003503. The sensor is the OmniVision OV5647 on the Pi's CSI socket. libcamera delivers YUV 4:2:0, and TurboJPEG turns that into `rgb8` and into JPEG. The node is `b003503_driver`.

| Topic | Type | Notes |
|---|---|---|
| `/artemis/camera/image` | `sensor_msgs/Image` | 1280×720 `rgb8` at 30 Hz, `frame_id` `camera_link`. This is `camera_image` in `mechanical/description/contract.yaml` |
| `/artemis/camera/camera_info` | `sensor_msgs/CameraInfo` | Same stamp as the image. Horizontal field is the module's 100°. Square pixels stand in for the unmeasured vertical field. Distortion is zero |
| `/artemis/camera/image/compressed` | `sensor_msgs/CompressedImage` | The same frame as JPEG |
| `/artemis/camera/still/compressed` | `sensor_msgs/CompressedImage` | One 2592×1944 JPEG per capture. Transient local |
| `/artemis/camera/capture` | `std_srvs/Trigger` | Takes that still. The video pauses while the sensor changes mode |

The video reads the 1296×972 mode, the whole field of view binned 2×2. The published frame is 16:9, so libcamera center-crops that 4:3 mode and the horizontal field stays 100°. The OV5647 has no autofocus. `rotate_180` is for a camera mounted upside down. If the camera is missing, or frames stop for 5 s, the node reopens it, retrying every second. Only one program can hold the camera. Parameters are in `config/b003503_driver.yaml`.

The tests encode and convert pictures in memory. They do not open the camera.

`src/artemis_mlx90640_driver` reads the Melexis MLX90640ESF-BAA on I2C bus 1, address `0x33`. The node is `mlx90640_driver`. It programs chess mode and the 8 Hz refresh, then reads each subpage. A published frame is the subpage that just arrived merged with the previous one, so each pixel is at most one subpage old. The first message waits until both subpages have arrived. 16 Hz is `refresh_hz: 16` in `config/mlx90640_driver.yaml` plus the Pi I2C clock at 400 kHz. That clock is firmware on the Artemis Pi: `dtparam=i2c_arm_baudrate=400000` in `/boot/firmware/config.txt`, then a reboot. At the default 100 kHz a frame read overlaps the next subpage.

| Topic | Type | Notes |
|---|---|---|
| `/artemis/thermal/image` | `sensor_msgs/Image` | 32×24 `mono16` at 8 Hz, `frame_id` `thermal_link`. Each sample is a little-endian int16 count of tenths of a degree C. This is `thermal_image` in `mechanical/description/contract.yaml` |
| `/artemis/thermal/camera_info` | `sensor_msgs/CameraInfo` | Same stamp as the image. 110° by 75°, the BAA field. Distortion is zero |

The object temperature uses the datasheet calibration in the sensor's EEPROM. Emissivity defaults to 0.95, and the reflected temperature is the sensor's own ambient reading. Broken pixels are filled from their neighbours. If the chip is missing, the node reopens it, retrying every second. Parameters are in `config/mlx90640_driver.yaml`.

The tests unpack a synthetic EEPROM and check the supply, ambient, and a zero-radiance pixel. They do not open I2C.

`src/artemis_d430_driver` reads the Intel RealSense D430 on its D4 board. librealsense sees that pair as a D400 USB device. The D4 board computes the depth. The node is `d430_driver`. It asks for 848×480 at 30 Hz, which is the mode in the contract, and turns the infrared projector on.

| Topic | Type | Notes |
|---|---|---|
| `/artemis/depth/image` | `sensor_msgs/Image` | 848×480 `16UC1` at 30 Hz, `frame_id` `depth_link`. Each sample is a little-endian count of millimetres. 0 is no return. This is `depth_image` in `mechanical/description/contract.yaml` |
| `/artemis/depth/camera_info` | `sensor_msgs/CameraInfo` | The D4 board's intrinsics for that mode. Inverse Brown-Conrady is published as `plumb_bob` |

The datasheet's closest return at 848×480 is 195 mm, and the far end is about 10 m. The node does not clip either one. The data wires belong on the Pi's USB 3 port; USB 2 cannot carry this mode. If the device is missing, or frames stop for 5 s, the node reopens it, retrying every second. Parameters are in `config/d430_driver.yaml`.

The tests convert Z16 samples and build a camera model. They do not open USB.

`src/artemis_edulite_driver` opens SocketCAN `can0`. The node is `edulite_driver`. The MKS CANable 2.0 Pro on the Artemis Pi currently runs stock CANable2 firmware, so the host must create `can0` with `slcand` or with candlelight firmware before this node starts. The twelve RobStride EduLite 05 motors speak extended CAN 2.0 at 1 Mbit/s. The frames are the RobStride private protocol: host id `0xAA`, message type in bits 24..28, and a parameter write for the position loop. The first command for a motor writes run mode `1` (`0x7005`), then `loc_ref` (`0x7016`) as a little-endian float in radians, then enable. Later commands write `loc_ref` only. A motor with no command yet stays disabled. Type-2 feedback carries the shaft angle as a big-endian count over ±4π, plus velocity and torque on the type-1 scales (88 rad/s and 34 N·m).

| Topic | Type | Notes |
|---|---|---|
| `/artemis/joint_command` | `sensor_msgs/JointState` | Subscribed. `position` is radians. Names are the URDF joint names. An empty `name` with 12 positions uses contracted order: FL, FR, RL, RR, and within each leg hip, thigh, calf. This is `joint_command` in `mechanical/description/contract.yaml` |
| `/artemis/joint_states` | `sensor_msgs/JointState` | Published at 100 Hz from feedback. `position` radians, `velocity` rad/s, `effort` N·m. A joint is omitted until its first feedback frame, so a missing motor is not reported as the zero pose |

Bring `can0` up on the host before launch, using one of the two commands in the workspace section. The host sets the bitrate; the node only opens the socket. A container sees `can0` with host networking. If the interface is missing, the node reopens it, retrying every second. `motor_ids` is the twelve CAN ids in contracted order and defaults to 1 through 12. `mechanical/description/contract.yaml` still has `can_codec: unwritten`. Parameters are in `config/edulite_driver.yaml`.

The tests check the joint order and the request and feedback bytes. They do not open a socket.

`src/artemis_pico_driver` is the link to the Pico. The node is `pico_link`. The Pico lines, the flash steps, and the LED pattern are in `../firmware/README.md`. The Artemis Pico already streams `SNAP` and `LDP` on USB serial after `RATE` and `STREAM ON`. This node subscribes to `std_msgs/UInt16` on `/artemis/pico/rate` and writes `RATE <hz>` on the Pico's USB serial, then `STREAM ON`. Nothing in this tree publishes that topic yet. Until the first rate arrives, the Pico is left on its own clock and is not told to stream.

| Topic | Type | Notes |
|---|---|---|
| `/artemis/pico/rate` | `std_msgs/UInt16` | Subscribed. Hertz, 1 to 2000. The publisher for this clock is still unwritten |
| `/artemis/imu` | `sensor_msgs/Imu` | From each `SNAP`. Specific force in the packet is in g and is published in m/s² (`9.81` m/s² per g). Gyro is published in rad/s. `frame_id` `imu_link`. Orientation covariance is -1 |
| `/artemis/feet` | `std_msgs/Float64MultiArray` | Four voltages from that same `SNAP`, order FL, FR, RL, RR |
| `/artemis/range` | `sensor_msgs/Range` | TF-Luna distance from that `SNAP`, metres, `frame_id` `tfluna_link`. A `dist_cm` of -1 is not published |
| `/artemis/scan` | `sensor_msgs/LaserScan` | LD19. Each `LDP` line is one 47-byte packet. A revolution is one scan, `frame_id` `lidar_link` |

The port defaults to `/dev/ttyACM0`. If it is missing, the node reopens it, retrying every second. Parameters are in `config/pico_link.yaml`.

The tests parse `SNAP` and `LDP` lines and assemble one lidar revolution. They do not open a serial port.

`src/artemis_ncs2_driver` loads one OpenVINO IR onto the Intel NCS2. The node is `ncs2_driver`. OpenVINO 2022.3.2 in the Jazzy image compiles that IR for `MYRIAD`. Ports, shapes, and element types come from the compiled model, so a new IR does not need a driver change. ROS tensors are `Float32MultiArray`. The node converts to and from the model's own type (`f32`, `f16`, `i32`, `u8`). Inference runs when every input has a sample, using the latest values. The IR belongs at `models/model.xml`, with the matching `.bin` beside it. The container sees that as `/ws/models/model.xml`.

| Topic | Type | Notes |
|---|---|---|
| `/artemis/ncs2/in/<port>` | `std_msgs/Float32MultiArray` | Subscribed. One topic per model input. `<port>` is the OpenVINO tensor name with non-alphanumeric bytes turned into `_` |
| `/artemis/ncs2/out/<port>` | `std_msgs/Float32MultiArray` | Published after each infer. One topic per model output. `layout.dim` carries that port's shape |
| `/artemis/ncs2/input` | `std_msgs/Float32MultiArray` | Subscribed only when the model has one input. Same tensor as that input's `/in/` topic |
| `/artemis/ncs2/output` | `std_msgs/Float32MultiArray` | Published only when the model has one output. Same tensor as that output's `/out/` topic |
| `/artemis/ncs2/io` | `std_msgs/String` | Port list after the model loads: name, element type, shape, and topic. Transient local |

The data length on an input must equal the product of that port's shape. A mismatch is dropped. Dynamic shapes are rejected; the NCS2 wants a fixed IR. If the stick or the IR is missing, the node retries every second. Parameters are in `config/ncs2_driver.yaml`. The contract names the stick `movidius_ncs2` and the OpenVINO device `MYRIAD`. After the container is up, this should print `CPU` and `MYRIAD`:

```bash
docker/dev.sh bash /ws/docker/check_openvino.sh
```

The tests pack shapes, topic names, and float16 conversion. They do not open the stick.

## later

Firmware is complete. The Artemis Pico prints `SNAP` and `LDP` on USB serial. `artemis-onboard.service` starts the Jazzy container on boot. The camera, thermal, Pico, EduLite, and NCS2 drivers above are in this tree. The RealSense D430 is not on the robot yet. Left in this directory, in this order:

1. A Pi publisher for the Pico clock. `pico_link` already subscribes to `/artemis/pico/rate` and writes `RATE <hz>` then `STREAM ON`. Nothing publishes that topic, so a launched `pico_link` never starts the stream. The Hz figure belongs in a yaml file in this tree, the same kind of file the drivers already load, so the value can be committed. The contract figure is 50 Hz (`snap_hz` and `control_hz` in `mechanical/description/contract.yaml`).
2. Run `edulite_driver` as the CANable publisher and subscriber. The node already subscribes to `/artemis/joint_command` and publishes `/artemis/joint_states` from the encoded shaft angles. Before launch, create `can0` on the host: either `slcand` on the CANable by-id path at 1 Mbit/s, or candlelight firmware and `ip link set can0 up type can bitrate 1000000`. The twelve CAN ids stay the `motor_ids` list in `config/edulite_driver.yaml`, contracted order FL, FR, RL, RR and within each leg hip, thigh, calf.
3. Run `ncs2_driver` as the NCS2 publisher and subscriber. Copy the OpenVINO IR to `models/model.xml` and the matching `.bin` beside it, then launch the node. Until that IR is present the node retries every second. `control` still owns the gait model; this driver only carries the tensors the compiled IR names.

Still beside those:

- The RealSense D430. The driver is in this tree. The camera is not on the robot yet.
- MLX90640 at 16 Hz. On the Artemis Pi, add `dtparam=i2c_arm_baudrate=400000` to `/boot/firmware/config.txt` and reboot. The driver cannot set that clock. Then set `refresh_hz: 16` in `config/mlx90640_driver.yaml`. This node publishes at 8 Hz until both are done.
- Main state machine. `control` still owns the gait model. This waits until the three items above are running.
