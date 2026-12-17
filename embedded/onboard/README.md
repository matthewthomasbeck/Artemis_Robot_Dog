## processes

`pico_link`, `actuators`, `cameras`, and `control` are the ROS 2 graph in `../README.md`. `gateway_link` is the fifth process. It pushes the regular camera stream and the sensor and actuator JSON to `gateway/stream/`, and it accepts an operator command from that program. The command is not a joint target. `actuators` still owns CAN, and `control` still owns the gait model.

## workspace

`src/` is a ROS 2 Jazzy workspace. Raspberry Pi OS is Debian 12, and Jazzy has no packages for it, so the packages build in the official `ros:jazzy` image, the same arrangement as Prowl's `edge/docker`. That image is not in this folder yet. It needs `libcamera-dev` and `libturbojpeg0-dev` for the Arducam package. The MLX90640 package uses `/dev/i2c-1` only. The Pi's I2C clock wants to be 400 kHz (`dtparam=i2c_arm_baudrate=400000` in `/boot/firmware/config.txt`); at the default 100 kHz an 8 Hz frame read overlaps the next subpage. `build/`, `install/`, and `log/` stay out of git.

```bash
colcon build --packages-select artemis_b003503_driver artemis_mlx90640_driver
colcon test --packages-select artemis_b003503_driver artemis_mlx90640_driver
ros2 launch artemis_b003503_driver b003503_driver.launch.py
ros2 launch artemis_mlx90640_driver mlx90640_driver.launch.py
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

`src/artemis_mlx90640_driver` reads the Melexis MLX90640ESF-BAA on I2C bus 1, address `0x33`. The node is `mlx90640_driver`. It programs chess mode and the 8 Hz refresh, then reads each subpage. A published frame is the subpage that just arrived merged with the previous one, so each pixel is at most one subpage old. The first message waits until both subpages have arrived.

| Topic | Type | Notes |
|---|---|---|
| `/artemis/thermal/image` | `sensor_msgs/Image` | 32×24 `mono16` at 8 Hz, `frame_id` `thermal_link`. Each sample is a little-endian int16 count of tenths of a degree C. This is `thermal_image` in `mechanical/description/contract.yaml` |
| `/artemis/thermal/camera_info` | `sensor_msgs/CameraInfo` | Same stamp as the image. 110° by 75°, the BAA field. Distortion is zero |

The object temperature uses the datasheet calibration in the sensor's EEPROM. Emissivity defaults to 0.95, and the reflected temperature is the sensor's own ambient reading. Broken pixels are filled from their neighbours. If the chip is missing, the node reopens it, retrying every second. Parameters are in `config/mlx90640_driver.yaml`.

The tests unpack a synthetic EEPROM and check the supply, ambient, and a zero-radiance pixel. They do not open I2C.

The Pico link, the CAN actuator driver, the control loop, and the Intel NCS2 are not in this workspace. The RealSense D430 is the other camera, and it is not in this workspace yet. The LD19 and the MPU6050 have drivers in Prowl, and on this dog those two sensors are on the Pico.
