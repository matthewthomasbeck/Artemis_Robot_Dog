# onboard

ROS 2 Jazzy workspace for the Pi. Device facts: `../research/devices.md`. Rates and topics: `../../mechanical/description/contract.yaml`.

## docker

Raspberry Pi OS has no Jazzy packages. Build and run inside `docker/`. Run these from this folder, one command at a time.

```bash
docker/dev.sh image
docker/dev.sh up
docker/dev.sh colcon build
docker/dev.sh shell
docker/dev.sh down
```

The workspace mounts at `/ws`. Boot starts the container with `artemis-onboard.service`. Driver nodes stay off until launched.

## CAN

Bring `can0` up on the host before `edulite_driver`.

Stock CANable2 firmware:

```bash
sudo slcand -o -c -s8 /dev/serial/by-id/usb-Openlight_Labs_CANable2_* can0
sudo ip link set can0 up
```

Or candlelight firmware:

```bash
ip link set can0 up type can bitrate 1000000
```

## launch

```bash
docker/dev.sh ros2 launch artemis_pico_driver pico_link.launch.py
docker/dev.sh ros2 launch artemis_control control.launch.py
docker/dev.sh ros2 launch artemis_b003503_driver b003503_driver.launch.py
docker/dev.sh ros2 launch artemis_mlx90640_driver mlx90640_driver.launch.py
docker/dev.sh ros2 launch artemis_d430_driver d430_driver.launch.py
docker/dev.sh ros2 launch artemis_edulite_driver edulite_driver.launch.py
docker/dev.sh ros2 launch artemis_ncs2_driver ncs2_driver.launch.py
```

`pico_link` first, then `control`. `control` reads `config/artemis.yaml` and starts the Pico stream.

## packages

| Package | Node | Config |
|---|---|---|
| `artemis_pico_driver` | `pico_link` | `src/artemis_pico_driver/config/pico_link.yaml` |
| `artemis_control` | `control` | `config/artemis.yaml` |
| `artemis_b003503_driver` | `b003503_driver` | `src/artemis_b003503_driver/config/b003503_driver.yaml` |
| `artemis_mlx90640_driver` | `mlx90640_driver` | `src/artemis_mlx90640_driver/config/mlx90640_driver.yaml` |
| `artemis_d430_driver` | `d430_driver` | `src/artemis_d430_driver/config/d430_driver.yaml` |
| `artemis_edulite_driver` | `edulite_driver` | `src/artemis_edulite_driver/config/edulite_driver.yaml` |
| `artemis_ncs2_driver` | `ncs2_driver` | `src/artemis_ncs2_driver/config/ncs2_driver.yaml` |

NCS2 IR: `models/model.xml` and the matching `.bin`. Stick check:

```bash
../../scripts/embedded/check_openvino.sh
```

## later

| Item | Need |
|---|---|
| EduLite | `can0` up, then `edulite_driver` |
| NCS2 | IR in `models/` |
| MLX90640 16 Hz | `dtparam=i2c_arm_baudrate=400000`, reboot, `refresh_hz: 16` |
| Gait loop | After CAN and NCS2 run |
