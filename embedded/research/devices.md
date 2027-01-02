# devices

Facts for the boards, sensors, and actuators that `onboard/` and `firmware/` run. Topic names, rates, and the 34-float observation also live in `mechanical/description/contract.yaml`.

## computers and buses

| Device | Where | Link | Software |
|---|---|---|---|
| Raspberry Pi 4B, 8 GB | Robot computer | — | `onboard/` |
| Raspberry Pi Pico | Sensor board | USB serial `/dev/ttyACM0` | `firmware/` |
| Intel NCS2 | USB on the Pi | OpenVINO `MYRIAD` | `ncs2_driver` |
| MKS CANable 2.0 Pro | USB on the Pi | SocketCAN `can0`, 1 Mbit/s | host brings `can0` up; `edulite_driver` opens it |

## sensors

| Device | Host | Bus | Native rate | ROS topic | Published units | In policy |
|---|---|---|---|---|---|---|
| MPU-6050 | Pico | I2C0 `0x68` | 100 Hz | `/artemis/imu` | m/s², rad/s | yes |
| FSR402 ×4 via ADS1115 | Pico | I2C0 `0x48` | 32 Hz each | `/artemis/feet` | V, order FL FR RL RR | yes |
| TF-Luna | Pico | UART1 GP9, 115200 | 100 Hz | `/artemis/range` | m | no |
| LD19 | Pico | UART0 GP1, 230400 | 10 Hz scan, 490 Hz packets | `/artemis/scan` | m, 360 bins | no |
| MLX90640 | Pi | I2C1 `0x33` | 8 Hz | `/artemis/thermal/image` | 32×24, tenths of °C | no |
| RealSense D430 | Pi | USB 3 | 30 Hz | `/artemis/depth/image` | 848×480, mm | no |
| Arducam B003503 | Pi | CSI | 30 Hz | `/artemis/camera/image` | 1280×720 `rgb8` | no |

## actuators

| Device | Count | Command | Feedback | Notes |
|---|---|---|---|---|
| EduLite 05 | 12 | `/artemis/joint_command`, radians | `/artemis/joint_states` at 100 Hz | CAN ids 1–12, order FL FR RL RR, hip thigh calf |

## Pico serial

| Pi sends | Pico does |
|---|---|
| `RATE <hz>` | Sets the SNAP clock, 1 to 2000. Contract value is 100 |
| `STREAM ON` | Prints `SNAP` and `LDP` |
| `STREAM OFF` | Stops those lines |
| `PING` `STATUS` `INIT` | Check and restart sensors |

| Pico prints | Contents |
|---|---|
| `SNAP` | IMU, four foot volts, mask, TF-Luna |
| `LDP` | One 47-byte LD19 packet |

`control` publishes `/artemis/pico/rate` and `/artemis/pico/stream`. `pico_link` turns those into the serial lines above.

## ROS topics

| Topic | Type | Node |
|---|---|---|
| `/artemis/pico/rate` | `std_msgs/UInt16` | `control` → `pico_link` |
| `/artemis/pico/stream` | `std_msgs/Bool` | `control` → `pico_link` |
| `/artemis/imu` | `sensor_msgs/Imu` | `pico_link` |
| `/artemis/feet` | `std_msgs/Float64MultiArray` | `pico_link` |
| `/artemis/range` | `sensor_msgs/Range` | `pico_link` |
| `/artemis/scan` | `sensor_msgs/LaserScan` | `pico_link` |
| `/artemis/thermal/image` | `sensor_msgs/Image` | `mlx90640_driver` |
| `/artemis/depth/image` | `sensor_msgs/Image` | `d430_driver` |
| `/artemis/camera/image` | `sensor_msgs/Image` | `b003503_driver` |
| `/artemis/joint_command` | `sensor_msgs/JointState` | `edulite_driver` |
| `/artemis/joint_states` | `sensor_msgs/JointState` | `edulite_driver` |
| `/artemis/ncs2/in/<port>` | `std_msgs/Float32MultiArray` | `ncs2_driver` |
| `/artemis/ncs2/out/<port>` | `std_msgs/Float32MultiArray` | `ncs2_driver` |

## observation, current policy

| Slot | Size | Source |
|---|---|---|
| joint position | 12 | `/artemis/joint_states` |
| joint velocity | 12 | `/artemis/joint_states` |
| base linear acceleration | 3 | `/artemis/imu` |
| base angular velocity | 3 | `/artemis/imu` |
| foot voltage | 4 | `/artemis/feet` |
