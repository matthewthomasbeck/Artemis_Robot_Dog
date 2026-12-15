## onboard

This folder holds the C++ ROS 2 software for the Raspberry Pi 4B with 8GB of memory. The package name is `artemis_onboard`. The same nodes and topics run on the Pi and in Isaac Sim, so `simulation/` can stand in for the robot. The Pi reads the MLX90640 thermal camera and the Arducam B003503 and runs the gait adjustment model on the Intel NCS2 as fast as it can. A USB-to-CAN adapter on this Pi commands the 12 EDULITE05 closed-loop actuators. Sensor samples arrive as packets from `firmware/`, so the Pi spends its time on video, gait, and actuator commands.

Five processes run here: `pico_link`, `actuators`, `cameras`, `control`, and `gateway_link`. `robot_state_publisher` publishes TF from the URDF. Isaac Sim is the other TF source, and the two do not run together. In the Isaac check, only `control` starts. Isaac publishes the sensor topics and subscribes to the joint command. `gateway_link` pushes the regular camera stream and the sensor and actuator JSON to `gateway/`, and it accepts an operator command from `gateway/`. That command is not a joint target.

## firmware

This folder holds the software for the Raspberry Pi Pico. The Pico listens to the TF-Luna single-point LiDAR, the ADS1115 with its four thin-film pressure sensors, and the MPU6050 IMU. It packs each round of samples into one SNAP and forwards each LD19 packet as its own LDP line. The MLX90640 is on the Pi, not on this board. The Pico's own clock keeps those sensors concurrent. The Linux scheduler on the Pi never samples them one at a time.

`src/main.cpp` answers PING, STATUS, and STREAM. `src/bus/` and `src/devices/` are the driver stubs. They are not called yet.

## relationships

`onboard/` sends camera frames through `gateway/` when model(s) run on the desktop, and `inference/` returns those results the same way. The gait adjustment model stays on the Intel NCS2 inside `onboard/`'s control process. `gateway_link` gives `gateway/` the regular camera stream and the sensor and actuator JSON. `gateway/` sends both on to `cloud/backend/`, and `cloud/frontend/` shows them. A command from that person arrives along `cloud/frontend/` to `cloud/backend/` to `gateway/` to `onboard/`, which drives the actuators over CAN. A command whose target is `inference/` stops at the desktop. `firmware/` keeps feeding `onboard/` the sensor packets those commands and the gait model rely on. `simulation/` connects through Isaac Sim's ROS 2 bridge to the same topics, so a simulated dog and the Pi present one graph.
