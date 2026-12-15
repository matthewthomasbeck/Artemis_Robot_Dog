## processes

`pico_link`, `actuators`, `cameras`, and `control` are the ROS 2 graph in `../README.md`. `gateway_link` is the fifth process. It pushes the regular camera stream and the sensor and actuator JSON to `gateway/stream/`, and it accepts an operator command from that program. The command is not a joint target. `actuators` still owns CAN, and `control` still owns the gait model.
