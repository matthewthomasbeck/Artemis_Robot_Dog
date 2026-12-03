## onboard

This folder holds the ROS 2 software for the Raspberry Pi 4B with 8GB of memory. The same nodes and topics run on the Pi and in Isaac Sim, so `simulation/` can stand in for the robot. The Pi reads the MLX90640 thermal camera and the Arducam infrared camera and runs the gait adjustment model on the Intel NCS2 as fast as it can. A USB-to-CAN adapter on this Pi commands the 12 EDULITE05 closed-loop actuators. Sensor samples arrive as packets from `firmware/`, so the Pi spends its time on video, gait, and actuator commands.

## firmware

This folder holds the software for the Raspberry Pi Pico. The Pico listens to the TF-Luna single-point LiDAR, the ADS1115 with its four thin-film pressure sensors, and the MPU6050 IMU. It packs each round of samples into one uniform packet and sends that packet to `onboard/`. The Pico's own clock keeps those sensors concurrent. The Linux scheduler on the Pi never samples them one at a time.

## relationships

`onboard/` sends camera frames through `gateway/` when model(s) run on the desktop, and `inference/` returns those results the same way. The gait adjustment model stays on the Intel NCS2 in `onboard/`. `gateway/` also sends one regular frame to `cloud/backend/`, and `cloud/frontend/` shows it, so a person sees what the cameras see. A command from that person arrives along `cloud/frontend/` to `cloud/backend/` to `gateway/` to `onboard/`, which drives the actuators over CAN. `firmware/` keeps feeding `onboard/` the sensor packets those commands and the gait model rely on. `simulation/` connects through Isaac Sim's ROS 2 bridge to the same topics, so a simulated dog and the Pi present one graph.
