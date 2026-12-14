#!/usr/bin/env python3
"""Print the ROS 2 graph Isaac Sim has to match.

Training does not use ROS. After a policy is exported, an Isaac Sim stage
publishes these topics and subscribes to the joint command. Set the OmniGraph
node namespace aside and type these topic names in. The Joint States shortcut
defaults to /joint_states and /joint_command, which are not this graph.
"""

from __future__ import annotations

import sys
from pathlib import Path

_ONBOARD = Path(__file__).resolve().parents[2] / "embedded" / "onboard"
if str(_ONBOARD) not in sys.path:
    sys.path.insert(0, str(_ONBOARD))

from artemis_onboard.contract import load  # noqa: E402


def main() -> None:
    data = load()
    print(f"ROS 2 {data['ros']['distro']}. The Pi uses the same distro.")
    print("Subscribe:")
    print(f"  {data['topics']['joint_command']}  {data['ros']['joint_message']}  position targets, radians")
    print("Publish:")
    rows = [
        ("joint_states", "sensor_msgs/JointState", "12 joints, contracted order, 100 Hz"),
        ("imu", "sensor_msgs/Imu", "specific force and angular velocity, orientation covariance -1"),
        ("feet", "std_msgs/Float64MultiArray", "4 voltages, FL FR RL RR, held between ADS samples"),
        ("range", "sensor_msgs/Range", "TF-Luna, meters, frame tfluna_link"),
        ("scan", "sensor_msgs/LaserScan", "LD19, frame lidar_link, 10 Hz"),
        ("thermal_image", "sensor_msgs/Image", "32x24 mono16, tenths of a degree C, 8 Hz"),
        ("depth_image", "sensor_msgs/Image", "848x480 16UC1 millimeters, 30 Hz"),
        ("camera_image", "sensor_msgs/Image", "1280x720 rgb8, 30 Hz"),
    ]
    for key, message, note in rows:
        print(f"  {data['topics'][key]}  {message}  {note}")
    print("TF from the same URDF. Do not run robot_state_publisher at the same time.")
    print("Publish /clock and set use_sim_time only while Isaac is the clock.")


if __name__ == "__main__":
    main()
