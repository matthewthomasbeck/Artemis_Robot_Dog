## processes

`pico_link`, `actuators`, `cameras`, and `control` are the ROS 2 graph in `../README.md`. `gateway_link` is the fifth process. It pushes the regular camera stream and the sensor and actuator JSON to `gateway/stream/`, and it accepts an operator command from that program. The command is not a joint target. `actuators` still owns CAN, and `control` still owns the gait model.

## workspace

`src/` is a ROS 2 Jazzy workspace. Raspberry Pi OS is Debian 12, and Jazzy has no packages for it, so the packages build in the official `ros:jazzy` image, the same arrangement as Prowl's `edge/docker`. That image is not in this folder yet. The image needs `libcamera-dev` and `libturbojpeg0-dev` before this package will configure. `build/`, `install/`, and `log/` stay out of git.

```bash
colcon build --packages-select artemis_b003503_driver
colcon test --packages-select artemis_b003503_driver
ros2 launch artemis_b003503_driver b003503_driver.launch.py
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

The Pico link, the CAN actuator driver, the control loop, and the Intel NCS2 are not in this workspace. The MLX90640 and the RealSense D430 are other cameras, and they are not this package. The LD19 and the MPU6050 have drivers in Prowl, and on this dog those two sensors are on the Pico.
