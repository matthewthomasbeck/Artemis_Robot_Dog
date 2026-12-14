## mechanical

This folder holds the body of the dog. `cad/parts/` is one editable model per part, `cad/assemblies/` fastens those parts into links, and `printing/` mirrors the part names with files for the printer. `description/` is the URDF and the link meshes. `simulation/robot/` is generated from that URDF, and `embedded/pi/` is the ROS 2 software that runs the same link structure on the Pi.

## electrical

This folder holds the electrical record of the dog. `components/` is one folder per device, `schematics/` wires those devices together, and `spice/` simulates only the circuits that need a check. The EDULITE05 limits and delay in those notes are what `simulation/actuators/` trains against. The same devices are what `embedded/` drives and reads.

## embedded

This folder holds the software on the robot. `pi/` is the C++ ROS 2 software on the Raspberry Pi 4B. It reads the thermal and infrared cameras, runs the gait adjustment model on the Intel NCS2, and commands the twelve EDULITE05 actuators over USB-to-CAN. `firmware/` is the Pico, which packs the LiDAR, the pressure sensors, and the IMU into one uniform packet per round. `onboard/` is the Python reader of the shared contract that `simulation/` imports. `pi/` loads the stair policy from `simulation/policy/` and speaks the same topics that `simulation/ros2/` uses. Camera frames and desktop-model results pass through `gateway/`.

## gateway

This folder holds the router Pi. `network/` is the WiFi the robot and the desktop join. `stream/` carries camera frames from `embedded/` to `inference/` when a model runs on the desktop, and carries those results back. The gait adjustment model stays in `embedded/`. `stream/` also sends one regular frame up to `cloud/backend/` and passes a person's commands back down to `embedded/`.

## inference

This folder is where model(s) can optionally run on the desktop. Frames arrive from `embedded/` through `gateway/`, and results return the same way. That exchange stays on the gateway Pi's network. The gait adjustment model stays in `embedded/`. The layout inside this folder is not set yet.

## simulation

This folder trains the stair-climbing policy in Isaac Lab. `robot/` is the USD generated from `mechanical/description/`. `actuators/` uses the EDULITE05 numbers from `electrical/components/`. `sensors/` follows the packet from `embedded/firmware/`. `tasks/` runs PPO on many dogs at once, with no ROS 2 in that loop. `policy/` holds the exported model, `IO_descriptors.yaml`, and `env.yaml`, which `embedded/pi/` loads. `ros2/` joins Isaac Sim to the same topics as the Pi. The gait adjustment model remains in `embedded/`.

## cloud

This folder holds the public control site, separate from matthewthomasbeck.com. `frontend/` is the React website on Amplify. `backend/` is the small EC2 API that checks Cognito logins, shows the one regular frame from `gateway/`, and passes commands back to `gateway/`. `infrastructure/` describes that Amplify app, this site's own user pool, and the small EC2 instance. Desktop inference streams stay on `gateway/` and do not pass through the EC2 instance.

## media

This folder holds pictures, diagrams, and videos of the dog. It is a record of the work, and the other folders do not build from it.

## relationships

`mechanical/description/` and `electrical/components/` supply the body and the actuator numbers that `simulation/` trains on. `embedded/firmware/` supplies the sensor packet that training observes. The trained policy loads onto `embedded/pi/`, and `simulation/ros2/` checks that Isaac Sim and the Pi present one graph. On the real network, `gateway/` connects `embedded/` and `inference/` for any model that runs on the desktop, while the gait adjustment model stays on the robot. A person watches one regular frame that travels from `embedded/` through `gateway/` to `cloud/backend/` to `cloud/frontend/`. A command travels back from `cloud/frontend/` to `cloud/backend/` to `gateway/` to `embedded/`.
