# output shape

This note is the first pass at what the gait model on the Intel NCS2 hands to the twelve EduLite 05 actuators. The stick publishes `std_msgs/Float32MultiArray` on `/artemis/ncs2/out/<port>`. The length of that array is the compiled IR output shape. A layer on the Pi then turns those floats into `/artemis/joint_command`, and `edulite_driver` writes CAN frames through the CANable.

The motor is a closed-loop module. The host names a target. The driver board inside the EduLite runs FOC and holds that target. The NCS2 therefore emits joint targets. PWM, phase current, and the CAN bytes stay below that layer.

Sources: `electrical/components/edulite05/specifications.md`, `electrical/components/edulite05/manual.pdf`, the EduLite record in `input_shape-sensors.md`, `mechanical/description/contract.yaml`, and `artemis_edulite_driver`.

## what the motor is

RobStride EduLite 05, twelve of them, one CAN bus at 1 Mbit/s, extended frames, private protocol by default. Rated 48 V, 15 V to 60 V. Peak torque 6 N·m. Rated 1.8 N·m at 100 rpm. No-load 430 rpm. Reduction 9:1. Encoder 14 bit, single turn. Status period 10 ms when active reporting is on. The shaft numbers in the contract are already after the 9:1 reduction.

Each motor has its own CAN id, 1 through 127. The Artemis driver defaults to ids 1 through 12 in contracted order: FL hip, thigh, calf, then FR, RL, RR. Host id in the driver yaml is `0xAA`.

Power-on default is operation control mode, also called motion control. The motor stays disabled until an enable frame arrives. A mode change wants the motor stopped first. The manual says: do not switch control mode while the joint is running; send stop, then switch.

## control modes the motor accepts

Private-protocol `run_mode` (`0x7005`):

| `run_mode` | Name | What one command carries | Fit for a 50 Hz gait loop |
|---|---|---|---|
| 0 | Operation / motion control | Type-1 frame: target angle, target speed, Kp, Kd, feedforward torque | Strong. This is the MIT-style impedance command most learned quadruped policies use |
| 1 | Position PP | `loc_ref` plus `vel_max` and `acc_set`. Point-to-point profile | Weak. Speed and acceleration cannot change during a move |
| 2 | Velocity | `spd_ref`, with `limit_cur` and `acc_rad` | Unused for this dog |
| 3 | Current | `iq_ref`, −11 A to 11 A | Unused for this dog |
| 5 | Position CSP | `loc_ref` plus `limit_spd`. Cyclic position stream | Usable. This is the position mode meant for a stream of targets |

CSP setup in the manual: write `run_mode` 5, enable, write `limit_spd` (`0x7017`, 0 to 50 rad/s), then write `loc_ref` (`0x7016`, radians) as often as the loop wants.

PP setup: write `run_mode` 1, enable, write `vel_max` (`0x7024`), write `acc_set` (`0x7025`), then `loc_ref`.

Operation-control setup: enable, then a type-1 frame every cycle. The law inside the motor is `t_ref = Kd * (v_set - v) + Kp * (p_set - p) + t_ff`. Type-1 scales for this motor: angle ±4π, speed ±50 rad/s, Kp 0 to 500, Kd 0 to 5, torque ±6 N·m.

The current contract action is `joint_pos_target`, 12 radians, absolute, zero at the calibration pose with the leg hanging straight down. That matches CSP or PP: one float per joint. It does not carry Kp, Kd, or feedforward torque. Those stay as motor parameters, and `stiffness` and `damping` in the contract are still null.

## what the current driver actually sends

`edulite_driver` is a position loop.

First command for a motor: write `run_mode` 1 (PP), write `loc_ref`, then enable. Later commands write `loc_ref` only. Each of those is an extended 8-byte frame. Request id: motor id in bits 7..0, host id in bits 15..8, message type in bits 24..28. Type 18 is a parameter write. Type 3 is enable. `loc_ref` is a little-endian float32 in radians in bytes 4..7. Parameter index sits in bytes 0..1, little-endian.

ROS input to that driver: `sensor_msgs/JointState` on `/artemis/joint_command`. Names and positions in radians. Empty names and 12 positions means contracted order. A motor with no command yet stays disabled.

The NCS2 output for the current policy is therefore 12 `float32` values, same order, same units. The Pi layer clips each value to the joint limit once that limit is measured (`angle_limit_rad` is still null) and publishes the `JointState`.

## what the motor sends back

Type-2 feedback, also 8 bytes, also extended. The motor can send this as a reply to a command, and it can send it on a timer once active reporting is enabled with type 24. Default reporting is off. Default interval is 10 ms, which is the 100 Hz figure in the contract.

Payload, high byte first:

- Bytes 0..1: angle, 0..65535 over −4π..4π
- Bytes 2..3: angular velocity
- Bytes 4..5: torque
- Bytes 6..7: temperature in °C × 10

The id carries motor id, fault bits, and mode: 0 reset, 1 calibration, 2 run.

The EL05 manual type-2 scales are angle ±4π, velocity ±50 rad/s, torque ±6 N·m. The sample code in the same manual uses P ±12.57 rad, V ±50 rad/s, T ±5.5 N·m for the type-1 pack.

`input_shape-sensors.md` records the driver decode: angle ±4π, velocity ±88 rad/s, torque ±34 N·m. Those two spans are in `kVelocityFullScale` and `kTorqueFullScale`. They match a larger RobStride motor. On an EL05 they stretch the published `/artemis/joint_states` velocity and effort. Position decode already uses ±4π, so joint position is on the EL05 scale. The gait observation reads position and velocity, so the velocity scale has to match the motor before that observation is trusted.

The sensors note also records that `/artemis/joint_states` omits a joint until its first feedback frame. The observation tensor still wants 12 positions and 12 velocities.

## NCS2 output, first candidate

Keep the contract action. One IR output, 12 floats, `joint_pos_target`, contracted order, radians, 50 Hz.

```
NCS2  /artemis/ncs2/output   Float32MultiArray, 12 positions
  ->  clip to joint limits, hold last command if the infer is late
  ->  /artemis/joint_command  JointState
  ->  edulite_driver  loc_ref on can0
  ->  twelve EduLite 05
```

A later policy can emit operation-control instead: 12 × (position, velocity, Kp, Kd, torque) = 60 floats. That needs a driver path for type-1 frames, and training has to emit the same 60. CSP with 12 positions is the smaller first IR, and it matches the driver that already exists, once that driver is on CSP (`run_mode` 5) and the EL05 feedback scales.

Stop is type 4, data bytes zero. Fault clear is type 4 with byte 0 set to 1. Those belong to the state machine. They are not part of the 12-float gait output.

## open, and waiting on a choice

- Position CSP with 12 floats, or operation control with 60.
- Driver `run_mode`: the node writes 1 (PP). CSP is 5. The manual CSP sequence also writes `limit_spd`.
- EL05 type-2 velocity and torque scales, ±50 rad/s and ±6 N·m, against the driver's 88 and 34.
- Active reporting: off by default. The 100 Hz joint-state publish assumes type-2 frames keep arriving.
- Host id `0xAA` against the motor's stored `CAN_MASTER`. Manual examples use `0xFD`.
- Joint angle limits, still null in the contract, so the clip after the NCS2 has no numbers yet.
- `stiffness` and `damping`, still null. CSP uses the motor's own `loc_kp`. Operation control would take Kp and Kd on every type-1 frame.
