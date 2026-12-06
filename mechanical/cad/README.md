## setup

This folder is edited in FreeCAD, at `/Applications/FreeCAD.app` on the Intel Mac. The Fasteners Workbench adds screws, nuts, washers, and the tools that place them. FusedFilamentDesign adds a hole wizard, zip-tie channels, and an automatic fillet to the Part Design workbench. The Addon Manager also has the custom repository https://github.com/drfenixion/freecad.robotcad on the `main` branch. RobotCAD generates a ROS 2 robot description from the model, as URDF with launchers for Gazebo and RViz. Its dependency check also looks for the Python packages `mujoco` and `mcp`. `mujoco` is DeepMind's physics engine, used when a tool converts a MuJoCo model, and `mcp` is optional and serves RobotCAD's chat agent. Modeling and URDF export run with those two packages absent. The dog is trained in Isaac Lab, and the robot description stays in `description/`.

### artemis

#### physical attributes

- weight: 4.51 kg of parts with a stated weight. A check uses 4.55 kg. The twelve actuators and two packs are 4.29 kg of that. No target weight. The switch, the MPU6050, the four FSR402 sensors, the wire, the LD19 cable, the D430 cable, the printed parts, and the fasteners are not in the sum.
- rectangular profile: not stated
- hip distances: not stated
- thigh length: not stated
- calf length: not stated
- stairs: aimed at an 11 in tread and an 8 in riser. Not a measured result.

#### actuator specifications

- weight: 242 g, ±3 g
- length: not stated
- diameter: not stated
- hip torque: 6 N·m peak, 1.8 N·m at 100 rpm. Reduction 9:1. Same actuator at the hip and the knee.
- hip rotational speed: 430 rpm no load, ±10%
- knee torque: same as the hip
- knee rotational speed: same as the hip
- current: 7.4 A from the battery, each actuator

### boston dynamics spot

#### physical attributes

- weight: 33.8 kg with the battery. The Spot Gamma page lists 32.5 kg.
- rectangular profile: 1100 mm long, 500 mm wide. Walking height 520 mm to 700 mm, default 610 mm. This is the body envelope, not the hip rectangle.
- hip distances: not stated
- thigh length: not stated
- calf length: not stated
- stairs: US building code, typically a 7 in rise and a 10 to 11 in run. Maximum step height 300 mm.

#### actuator specifications

- weight: not stated
- length: not stated
- diameter: not stated
- hip torque: 44.9 N·m on each hip axis, from a 51:1 reduction and 0.88 N·m at the motor
- hip rotational speed: not stated
- knee torque: 37.2 N·m at a folded knee, up to 113.2 N·m near mid-travel. The knee is a ball screw and a pushrod, so the torque changes with angle.
- knee rotational speed: not stated

### eth zurich anymal

#### physical attributes

- weight: slightly under 30 kg (2016). ANYmal D is 50 kg, or 55.7 kg with the inspection payload. ANYmal C is not stated.
- rectangular profile: about 0.5 m tall (2016). ANYmal D, walking, is 930 mm long, 530 mm wide, and 890 mm high. ANYmal C is not stated.
- hip distances: ANYmal B, 554 mm front to back and 232 mm side to side. ANYmal C, 599.8 mm front to back and 208 mm side to side. ANYmal D is not stated.
- thigh length: about 250 mm (2016). ANYmal B model, 250 mm between the hip-flexion axis and the knee axis. ANYmal C, 285 mm. ANYmal D is not stated.
- calf length: about 250 mm (2016). ANYmal B model, the foot is 336 mm from the knee axis. ANYmal C, the foot is 349 mm from the knee axis. ANYmal D is not stated.
- stairs: ANYmal D, rise up to 230 mm and run at least 210 mm.

#### actuator specifications

- weight: ANYdrive, 0.9 kg. ANYmal C drive link, 2.04 kg. ANYmal D is not stated.
- length: ANYdrive, 93 mm. ANYmal C collision cylinder, 140 mm. ANYmal D is not stated.
- diameter: ANYdrive, 80 mm. ANYmal C collision cylinder, 100 mm. ANYmal D is not stated.
- hip torque: ANYdrive, 40 N·m peak and 15 N·m nominal. ANYmal C model limit, 80 N·m. The same module is used at the hip and the knee.
- hip rotational speed: ANYdrive, 12 rad/s (115 rpm). ANYmal C model limit, 7.5 rad/s (72 rpm).
- knee torque: same module as the hip
- knee rotational speed: same module as the hip

### unitree go2

#### physical attributes

- weight: about 15 kg with the battery
- rectangular profile: 700 mm long, 310 mm wide, 400 mm tall, standing
- hip distances: 386.8 mm front to back and 93 mm side to side at the abduction hips. The flexion hips are 95.5 mm farther out, so 284 mm side to side.
- thigh length: 213 mm
- calf length: 213 mm

#### actuator specifications

- weight: not stated
- length: not stated
- diameter: not stated
- hip torque: 23.7 N·m at the thigh in `go2_description`. The abduction joint is also 23.7 N·m. The product page says about 45 N·m for the largest joint motor, and the twelve motors differ.
- hip rotational speed: 30.1 rad/s (287 rpm) in `go2_description`, at the thigh and at the abduction joint
- knee torque: 35.55 N·m in `go2_description`
- knee rotational speed: 20.06 rad/s (192 rpm) in `go2_description`

### mit cheetah 3

#### physical attributes

- weight: 45 kg. The links of all four legs together are 2.7 kg.
- rectangular profile: body 600 mm long, 256 mm wide, 200 mm high
- hip distances: abduction hips at the corners of that 600 mm by 256 mm body. Flexion hips are 45 mm farther out.
- thigh length: 340 mm in the paper, 342 mm in Cheetah-Software
- calf length: 340 mm in the paper, 345 mm in Cheetah-Software

#### actuator specifications

- weight: not stated
- length: not stated
- diameter: not stated
- hip torque: 230 N·m after a 7.67:1 planetary reduction
- hip rotational speed: 21 rad/s (201 rpm)
- knee torque: the knee adds a 1.15 chain on top of the 7.67:1 planetary. A separate knee torque is not stated.
- knee rotational speed: not stated
- foot force: above 700 N straight down with the leg nearly folded, about 1.6 times body weight. Above 1000 N at 70% extension.

### mit mini cheetah

#### physical attributes

- weight: 9 kg
- rectangular profile: standing height about 300 mm. Length and width of the body envelope are not stated.
- hip distances: 380 mm front to back and 98 mm side to side. Flexion hips are 62 mm farther out.
- thigh length: 209 mm
- calf length: 175 mm

#### actuator specifications

- weight: 480 g
- length: 40 mm
- diameter: 96 mm
- hip torque: 17 N·m peak, 6.9 N·m continuous. The model limit is 18 N·m, from 3 N·m at the motor and a 6:1 reduction.
- hip rotational speed: 40 rad/s (382 rpm) at 24 V
- knee torque: model limit 28 N·m, from the same 3 N·m motor and a 9.33:1 reduction
- knee rotational speed: not stated
