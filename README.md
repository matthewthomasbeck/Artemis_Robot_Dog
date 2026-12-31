## mechanical

This folder holds the body of the dog. `cad/parts/` is one editable model per part, `cad/assemblies/` fastens those parts into links, and `printing/` mirrors the part names with files for the printer. `description/` is the URDF and the link meshes. `simulation/robot/` is generated from that URDF, and `embedded/onboard/` is the ROS 2 software that runs the same link structure on the Pi.

## electrical

This folder holds the electrical record of the dog. `components/` is one folder per device, `schematics/` wires those devices together, and `spice/` simulates only the circuits that need a check. The EDULITE05 limits and delay in those notes are what `simulation/actuators/` trains against. The same devices are what `embedded/` drives and reads.

## embedded

This folder holds the software on the robot. `onboard/` is the C++ ROS 2 software on the Raspberry Pi 4B. It reads the thermal and infrared cameras, runs the gait adjustment model on the Intel NCS2, and commands the twelve EDULITE05 actuators over USB-to-CAN. `firmware/` is the Pico, which packs the LiDAR, the pressure sensors, and the IMU into one uniform packet per round. `onboard/` loads the stair policy from `simulation/policy/` and speaks the same topics that `simulation/ros2/` uses. It also gives `gateway/` the regular camera stream and a JSON reading of the sensors and actuators. Thermal and depth frames leave the robot as raw pictures. Camera fusion for the operator stays off this Pi. Desktop model frames pass through `gateway/` and stay on that network.

## gateway

This folder holds the router Pi. `network/` is the WiFi the robot and the desktop join. The kernel carries camera frames from `embedded/` to `inference/` and carries those results back. The gait adjustment model stays in `embedded/`. Camera fusion of the regular camera, the thermal camera, and the depth camera stays off the robot Pi. This folder is one possible home for that fuse code. `stream/` sends the regular camera stream and a JSON stream up to `cloud/backend/`. The JSON stream holds sensor and actuator readings from `embedded/onboard/` and diagnostics from `inference/`. A command from `cloud/backend/` comes back through `stream/` to `embedded/onboard/` or to `inference/`.

## inference

This folder is where model(s) can optionally run on the desktop. Frames arrive from `embedded/` through `gateway/` on the local network, and results return the same way. Diagnostics go up through `gateway/stream/` to `cloud/backend/`, and a command for these models comes back the same way. The gait adjustment model stays in `embedded/`. Camera fusion for the operator can live here, on the desktop, or on `gateway/`.

## simulation

This folder trains the stair-climbing policy in Isaac Lab. `robot/` is the USD generated from `mechanical/description/`. `actuators/` uses the EDULITE05 numbers from `electrical/components/`. `sensors/` follows the packet from `embedded/firmware/`. `tasks/` runs PPO on many dogs at once, with no ROS 2 in that loop. `policy/` holds the exported model, `IO_descriptors.yaml`, and `env.yaml`, which `embedded/onboard/` loads. `ros2/` joins Isaac Sim to the same topics as the Pi. The gait adjustment model remains in `embedded/`.

## cloud

This folder holds the public control site, separate from matthewthomasbeck.com. `frontend/` is the React website on Amplify. `backend/` is the Laravel API on a small EC2 instance. It checks Cognito logins, serves the regular camera stream and the JSON stream that `gateway/` posts, and passes a command through `gateway/` to `embedded/onboard/` or to `inference/`. `infrastructure/` describes that Amplify app, this site's own user pool, and the small EC2 instance. Desktop model frames stay on `gateway/` and do not pass through the EC2 instance. Thermal frames and depth frames stay on that same local network. A fused operator view, when it exists, is built off the robot.

## media

This folder holds pictures, diagrams, and videos of the dog. It is a record of the work, and the other folders do not build from it.

## relationships

`mechanical/description/` and `electrical/components/` supply the body and the actuator numbers that `simulation/` trains on. `embedded/firmware/` supplies the sensor packet that training observes. The trained policy loads onto `embedded/onboard/`, and `simulation/ros2/` checks that Isaac Sim and the Pi present one graph. On the real network, `gateway/` connects `embedded/` and `inference/` for any model that runs on the desktop, while the gait adjustment model stays on the robot. Camera fusion for the operator stays off the robot Pi, on `gateway/` or on `inference/`. A person watches the regular camera stream and the JSON stream. Both travel from `gateway/` to `cloud/backend/` to `cloud/frontend/`. A command travels back from `cloud/frontend/` to `cloud/backend/` to `gateway/`, and then to `embedded/onboard/` or to `inference/`.
