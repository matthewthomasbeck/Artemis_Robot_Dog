## multi-threaded architecture

There will most definitely need to be multiple threads; in my mind, I think that there at least needs to be a separation between the whatever loop is needed for the state machine to send/receive
commands from the gateway, (n * needed video feeds) loops to send video streams to the gateway (not all cameras are as fast), a loop that takes in sensor data and updates stale data as quickly as
realistically possible (the RATE variable in artemis.yaml could be this), and the gait-adjustment loop that loops as fast as the NCS2 can realistically handle.



## requirements

Some cameras resolution will need to be intentionally 'dumbed-down' for the gait adjustment model and its loop/thread, namely the realsense depth camera, while also allowing me to send the full resolution
feed to the gateway should I want the inference/ directory or the cloud/frontend/ directory to utilize it. 

Another requirement is I want to send diagnostics at all times to the cloud/frontend/ so the user can always see useful information like if all four pressure sensors are touching the ground, the current
positions of all actuators, the gyroscope/accelerometer data, etc.

Visually, it may be incredibly cool to see the night vision + thermal + depth cameras all at the same time. This should be toggle-able by the user via the website should they desire to fuse, as well as
giving the user some kind of way to shift/distort the cameras (within reason) as the sensor fusion is not perfect. IR + thermal is a must, and depth can join that view. Fusion runs off the gait
computer, so the onboard Pi keeps its time for cameras, CAN, and the NCS2. The robot publishes the raw frames. The fuse code belongs on `gateway/` or on `inference/`; that home is still open.
Regardless, I am begining to think that given the scope of commands, that there needs to be some kind of written command code.



## pipelines

Below are are my ideas for what each pipeline for a component of the robot would look like:

### initialization/setup

1. Set up detailed logging system.
2. Initialize NCS2 with dummy shape; if failure, log error and shut down system.
3. Initialize cameras; if any falures, log error and shut down system.
4. Initialize connections with Pico and CANAble; if any failures, log error and shut down system.
5. Initialize socket connection with gateway.
6. SLOWLY raise the quadruped to standing position.

### pico sensor data collection

1. Collect data from sensors at 'RATE' rate in artemis.yaml onboard the pico in firmware/.
2. Publish data to the raspberrypi onboard/ system.
3. Update and store all most recent data in some kind of data structure that way it is available for any other pipeline to use whenever necessary.

### raspberrypi camera data collection

* send frames from cameras to gateway/

1. Read latest frames from realsense, thermal, and IR cameras.
2. Store latest mjpeg frame for any other process to use incase other processes loop more quickly. 
3. Transmit latest frames to gateway/.

### raspberrypi EDULITE05 data collection

1. Read as often as possible each current encoded position for each actuator from CANAble publisher.
2. Update some dictionary or equivalent of x12 EDULITE actuator joint positions so they are available for any other pipeline to use whenever necessary.

### inference

1. Read sensor data from pico and realsense + current encoded actuator positions from raspberrypi.
2. Dumb down camera data from the realsense if applicable.
3. Take latest saved commanded movement vector from dedicated commanded movement vector queue (put there by the command listening/sending pipeline).
4. Normalize and optimize data for SB3 PPO gait model and publish tensors to the NCS2 subscriber.
5. Take output tensor from NCS2 publisher and command joints by taking commanded movements and placing in actuator movement queue.

### movement

1. Read joint movement queue and command actuators to move to positions if <joint>_IN_MOTION = False, else wait until <joint>_IN_MOTION = False.
2. Set some boolean <joint>_IN_MOTION = True when moving respective joint.
3. When <joint> has reached required position in joint movement queue where commanded position == encoded position, update that actuator's <joint>_IN_MOTION to False.

### command/data listening/sending

1. Listen for commands from gateway/ socket from off-robot inference from inference/ (separate from gait model) as well as commands from the cloud/backend/ from the cloud/frontend/.
2. Read current dictionary or the like for EDULITE05 joint positions, IMU data, etc. 
3. Update dedicated commanded movement vector queue for gait model as well as general command queue.
4. Send commands and data to gateway for respective end destination.

### health checks and failure avoidance

A. If raspberrypi temp getting too hot, immediately SLOWLY move the dog to neutral standing position, throttle all processes, and send error code to gateway/ and log.
B. If raspberrypi temp dangerously hot, immediately SLOWLY move the dog to down position, kill all processes, and send error code to gateway/ and log.
C. If raspberrypi voltage too low, send error code to gateway/ and log.
D. If raspberrypi loses connection to gateway, immediately SLOWLY move the dog to neutral position and keep retrying the connection.
E. If any sensor begins failing, immediately SLOWLY move the dog to down position and send error code to gateway/ and log.



## fusion

Camera fusion is an operator view. It lines up the B003503 picture, the MLX90640 thermal frame, and, when the toggle asks for it, the D430 depth frame. The website turns that view on, and it can shift or distort one camera against another, because the mounts and the fields of view do not match perfectly.

That work stays off `embedded/onboard/`. The Pi reads the three cameras, publishes the full frames, and spends the rest of its time on gait, CAN, and the NCS2. A fused picture is heavier than a JPEG of one camera, and it does not belong on the 50 Hz control loop.

The camera drivers publish those raw frames on the Pi. `gateway_link` already sends the regular camera stream to `gateway/`. Thermal and depth already stay on the gateway network. `cloud/backend/` currently serves the regular camera stream and the JSON stream. A fused preview can join that path later, after the fuse code has a home and after those raw frames reach the machine that fuses them.

Two homes are still open:

- `gateway/`. The router Pi already sees the robot frames and already talks to `cloud/`. Fusion there keeps the operator view on the local network even when the desktop is off.
- `inference/`. The desktop already receives camera frames through `gateway/` and already returns results the same way. Fusion there spends desktop compute, and the gateway Pi stays a router.

Until that choice is made, `embedded/` publishes raw frames only.



## inspiration

Professional dogs split the work by how fast each job has to finish. The motors close a current or PD loop on their own boards, thousands of times a second. A locomotion loop reads joints and the IMU and writes joint targets. A slower loop plans, maps terrain, or runs a heavy optimizer, and the locomotion loop keeps using that last answer until a new one arrives. Operator commands sit above all of that: sit, stand, walk, a velocity, a gait. Those commands are modes. The gait loop turns a mode into joint targets. Video, maps, and the operator screen run on their own clocks, and a late camera frame does not stall the legs.

That split is the same idea as the threads in the notes above. Sensor ingest can run as fast as the devices allow. The gait loop runs at the policy rate. Each camera stream runs at that camera's rate. The gateway command loop only has to keep up with a person.

### ANYMal

ANYmal is the closest published match to a learned stair policy. The 2016 robot carried three onboard PCs: locomotion, navigation, and an application PC for inspection video. ROS joined them. The real-time whole-body controller and the state estimator were timed by the CAN driver talking to the twelve actuators at 400 Hz. Readings and commands crossed shared memory, then ROS carried the slower work: foothold planning, laser mapping, path planning. The navigation PC sent velocity commands to the locomotion controller. The application PC handled inspection cameras. An operator laptop sat on WiFi.

ANYmal C kept that split. One locomotion PC, one navigation PC, and optionally a Jetson for learned perception. Inspection used RGB and thermal on a separate computer from the 400 Hz joint loop. Four depth cameras and a lidar fed mapping. The locomotion controller consumed a compact terrain view, and the raw camera frames stayed available for the operator and for inspection.

Two learned controllers from that line are worth copying as rates:

- Lee et al., 2020, blind locomotion. The network ran at 400 Hz on the onboard CPU. Motion generation ran at 50 Hz. Motion tracking, inverse kinematics, and joint PD ran at 400 Hz. A small state machine switched standing still and locomotion: a zero command held for 0.5 s stood the robot, and a direction command or body speed above 0.3 m/s started the gait. The command was a heading and a turn, from a person or from a navigator.
- Miki et al., 2022, perceptive locomotion, the stair and wild-terrain controller. The policy ran at 50 Hz and wrote joint position targets. An elevation map was built at 20 Hz from lidar or from RealSense depth cameras. Each policy tick sampled heights from the latest map. Missing map cells were filled with a stand-in value the policy had already seen in training. The operator command was `(vx, vy, yaw rate)`. Depth frames stayed in the mapper. The policy saw a few hundred height samples.

ANYmal therefore already does the dumbing-down this project needs: full depth or lidar for the map and for the operator, a reduced height sample for the gait model, and a 50 Hz policy clock. Artemis `control_hz` is that same 50 Hz. The D430 can keep publishing 848×480 for `gateway/` and `inference/`, while the NCS2 reads a pooled depth picture or a height sample.

### MIT Cheetah

Cheetah 3 is the model-based stack. Convex MPC planned ground-reaction forces at 20 to 50 Hz, depending on the gait, over a horizon of one gait cycle, 0.33 to 0.5 s. State estimation, swing-leg planning, and leg impedance ran at 1 kHz. The MPC result was held and reused by that 1 kHz loop until the next solve finished. The operator input in the MPC paper was a video-game controller: desired gait and a reference trajectory.

The later Cheetah 3 design paper puts optimal forces at 30 Hz, sent to the leg controllers. Leg-level control ran at 4.5 kHz, and motor current control at 20 kHz. The onboard estimator was two-stage: IMU for orientation, then a Kalman filter fusing accelerometer and leg kinematics for body position and velocity. Yaw still drifted without an external cue such as vision.

The software write-up of the Cheetah robots lists Cheetah 3 high-level to low-level commands at 1 kHz, and the low-level loop at 15 kHz on the later electronics, 5 kHz on the earlier revision. The low-level board accepted torque, foot force, and foot PD.

The useful pattern: a slow planner, a fast estimator and impedance loop, and a motor board that closes the last loop. Artemis already has that last loop inside each EduLite. The NCS2 is the slow planner. Joint feedback at 100 Hz and SNAP at 50 Hz are the estimator inputs.

### MIT Cheetah Mini

Mini Cheetah used the same software family, with the motor boards doing more of the work. Each actuator microcontroller ran joint PD at 40 kHz. High-level commands reached those boards at 500 Hz. The open Cheetah-Software notes say a user `runController` is called at 1 kHz, and leg data syncs with the hardware at about 700 Hz. The WBIC paper ran MPC at 30 Hz and whole-body impulse control at 500 Hz on the Mini Cheetah computer. MPC updated reaction forces only a few times per stance; the 500 Hz loop kept correcting posture and swing feet from the last force command.

Above those loops sat `ControlFSM`. Each tick: safety pre-check, read the RC mode, check for a transition, run the current state or the transition, safety post-check. Named modes included Passive, Stand Up, Balance Stand, Locomotion, and Recovery Stand. Passive commanded near-zero torque so the robot went limp. Recovery Stand was allowed to start from a tipped pose. Orientation outside about 1 rad of roll or pitch dropped the machine into that safe limp, except during recovery. Transitions ran across several ticks, so the robot lowered or rose instead of snapping. The RC mode was a number: off, stand, locomotion, recovery. That is a written command code.

Mini Cheetah is the state-machine reference. Artemis needs the same kind of modes before the NCS2 gait runs: disabled or limp, stand, walk, fault, and a stop that the EduLite already supports as type 4. The website command can be a mode plus a velocity, and `control` owns the switch.

### Spot

Spot is the operator-facing commercial dog. The SDK makes the safety rules explicit. Motor power stays off until an E-Stop endpoint is registered and keeps checking in. A missed check-in cuts motor power. A client that wants to move the robot acquires a lease; only one lease holder commands mobility, and other clients may still read state. A missed lease check-in starts a comms-loss procedure: sit if it can, then power off.

Mobility commands are sit, stand, self-right, velocity, trajectory, stop, and safe power off. The Xbox example maps buttons to walk, stand, sit, and stairs, and stick axes to move and turn. Commands are short-lived and resent, so a dead client lets the robot stop. Cameras and robot state are readable while the lease is held by someone else. Diagnostics and video stay up even when the gait is idle.

Artemis already says the gateway command is not a joint target. Spot is the reason: the person asks for a mode or a velocity, the onboard controller owns the joints, and a lost link has a defined stop. The JSON diagnostics stream in the requirements matches Spot's always-readable robot state.

### Unitree Go2

Go2 exposes two layers. Sport mode is the high-level machine: idle or default stand, balance stand, pose, locomotion, lie down, joint lock, damping, recovery stand, and sit. Gait type includes idle, trot, run, climb stair, and forward down stair. Sport state, including IMU, foot force, and body velocity, is published at 500 Hz. A `Move` velocity command is resent at 20 Hz or faster.

Low-level mode releases sport mode, then streams `LowCmd` at 500 Hz: per-motor position, velocity, torque, Kp, and Kd. Learned policies on this class of robot often infer at 50 Hz and hold that joint target while a faster PD loop tracks it. RMA on the A1 ran the base policy at 100 Hz and a slower adaptation module at 10 Hz, holding the last adaptation vector.

Go2 is the reminder that stair climbing is a gait type inside locomotion, selected by the state machine, and that a 50 Hz policy can sit on top of a faster joint loop. The EduLite position or CSP loop is that joint loop. The NCS2 is the 50 Hz policy.

### what these dogs share, for Artemis

| Layer | Typical professional rate | Artemis today |
|---|---|---|
| Motor current / PD | 4.5 kHz to 40 kHz on the actuator | EduLite FOC on the motor, host writes a target |
| Joint command and proprioception | 400 Hz to 1 kHz | `/artemis/joint_states` at 100 Hz, SNAP at 50 Hz |
| Gait policy or MPC | 30 Hz to 50 Hz, some learned policies at 400 Hz | `control_hz` 50 Hz, NCS2 as fast as the IR finishes |
| Terrain map or elevation | about 20 Hz | D430 at 30 Hz, then a reduced sample for the IR |
| Operator command | 20 Hz or on change, resent | gateway command, not a joint target |
| Video and diagnostics | camera native rate, state always readable | `gateway_link`, full frames, JSON |

Hold the last slow result. ANYmal holds the last elevation map between 20 Hz updates. Cheetah holds the last MPC forces between 30 Hz solves. The NCS2 driver already infers from the latest sample of every input. A 30 Hz depth frame and an 8 Hz thermal frame fit that same hold.

Keep perception copies. ANYmal built a map for the policy and still streamed cameras for inspection. Artemis can publish full D430, B003503, and MLX90640 frames to `gateway_link`, and give `control` only the reduced tensors in `input_shape-sensors.md`. Fusion of those full frames stays off the gait computer, on `gateway/` or on `inference/`.

Put modes above the policy. Cheetah `ControlFSM`, Go2 sport modes, and Spot sit/stand/walk/stairs all sit above joint targets. The first Artemis command code can be small: idle, stand, walk, stair, stop, plus a velocity or heading. `input_shape-command_vector.md` is that vector. Faults, a tipped IMU, a missing motor, and a lost gateway link belong in `control`, which already owns the gait model.

Sources used for the rates above: Hutter et al., ANYmal IROS 2016 and Advanced Robotics 2017; Lee et al., Science Robotics 2020; Miki et al., Science Robotics 2022; Di Carlo, MIT thesis on Cheetah software; Cheetah 3 design paper and the Cheetah 3 convex MPC paper; Mini Cheetah WBIC+MPC paper, arXiv 1909.06586; Boston Dynamics Spot SDK docs; Unitree Go2 sport-mode interface. Local mechanical notes in `mechanical/research/robot_dogs/` cover size and torque. Loop rates live in the papers and SDKs.
