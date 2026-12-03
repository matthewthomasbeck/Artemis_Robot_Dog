## robot

This folder holds the USD of the dog, generated from `mechanical/description/`. Link lengths, joint axes, and inertias, including the mass of each EDULITE05, come from that URDF and its meshes. When the CAD changes, this USD is regenerated from it. Isaac Lab and Isaac Sim both load this file.

## actuators

This folder holds the EDULITE05 model used during training. Torque limits, speed limits, encoder resolution, and command delay start from the notes in `electrical/components/`. Logs from the real units can replace that first model with a frozen actuator network. `tasks/` trains against this model, and the same gains and limits are written into the exported `env.yaml` in `policy/`.

## sensors

This folder holds the sensor model for training. Each simulated reading uses the packet layout and rate from `embedded/firmware/`, plus noise measured from the real part. The observations are the twelve joint positions and velocities, the IMU packet, and the foot contacts from the pressure sensors. `tasks/` reads this set, and `policy/` records the order in `IO_descriptors.yaml`.

## tasks

This folder holds the Isaac Lab PPO task. Training runs many dogs in parallel, with no ROS 2 in the loop. The stairs are a curriculum of step heights and surfaces, and friction, mass, center of mass, and command delay vary around the measured values. The task loads the body from `robot/`, the joints from `actuators/`, and the readings from `sensors/`.

## policy

This folder holds the exported policy that `embedded/onboard/` loads. A finished run places the deployed model here, with `IO_descriptors.yaml` and `env.yaml`. The descriptor fixes observation order, the twelve joint targets, scales, and joint names. `env.yaml` fixes the control rate, the gains, and the actuator limits.

## ros2

This folder holds the Isaac Sim side of the ROS 2 graph. After a policy is exported, Isaac Sim publishes joint state and accepts joint commands on the same topics as `embedded/onboard/`. The policy runs at the rate stored in `env.yaml`. This is the check that the simulated dog and the Pi present one graph.

## relationships

`robot/` is generated from `mechanical/description/`. `actuators/` takes its numbers from `electrical/components/`. `sensors/` follows the packet from `embedded/firmware/`. `embedded/onboard/` loads `policy/` and speaks the topics wired in `ros2/`. The gait adjustment model remains in `embedded/`. This folder trains the stair-climbing policy.
