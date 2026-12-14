"""Hold the calibration pose and assemble the policy observation.

The trained policy node replaces this one. It subscribes to the same topics
and publishes the same joint command.
"""

from __future__ import annotations

import rclpy
from rclpy.node import Node
from sensor_msgs.msg import Imu, JointState
from std_msgs.msg import Float64MultiArray

from artemis_onboard.contract import default_joint_position, joint_names, load, observation_size
from artemis_onboard.observation import build


class Hold(Node):
    def __init__(self) -> None:
        super().__init__("hold")
        self._data = load()
        self._names = joint_names(self._data)
        self._position = None
        self._velocity = None
        self._acceleration = None
        self._gyro = None
        self._feet = None
        self._reported = False
        topics = self._data["topics"]
        self.create_subscription(JointState, topics["joint_states"], self._on_joints, 10)
        self.create_subscription(Imu, topics["imu"], self._on_imu, 10)
        self.create_subscription(Float64MultiArray, topics["feet"], self._on_feet, 10)
        self._command = self.create_publisher(JointState, topics["joint_command"], 10)
        self.create_timer(1.0 / self._data["rates"]["control_hz"], self._tick)

    def _on_joints(self, msg: JointState) -> None:
        index = {name: i for i, name in enumerate(msg.name)}
        try:
            self._position = [msg.position[index[name]] for name in self._names]
            if msg.velocity:
                self._velocity = [msg.velocity[index[name]] for name in self._names]
            else:
                self._velocity = [0.0] * len(self._names)
        except (KeyError, IndexError):
            self.get_logger().warning("joint_states is missing a contracted joint", throttle_duration_sec=5.0)

    def _on_imu(self, msg: Imu) -> None:
        self._acceleration = (
            msg.linear_acceleration.x,
            msg.linear_acceleration.y,
            msg.linear_acceleration.z,
        )
        self._gyro = (msg.angular_velocity.x, msg.angular_velocity.y, msg.angular_velocity.z)

    def _on_feet(self, msg: Float64MultiArray) -> None:
        if len(msg.data) != len(self._data["feet"]["order"]):
            return
        self._feet = list(msg.data)

    def _tick(self) -> None:
        command = JointState()
        command.header.stamp = self.get_clock().now().to_msg()
        command.header.frame_id = "base_link"
        command.name = self._names
        command.position = default_joint_position(self._data)
        self._command.publish(command)
        if None in (self._position, self._velocity, self._acceleration, self._gyro, self._feet):
            return
        vector = build(
            self._position,
            self._velocity,
            self._acceleration,
            self._gyro,
            self._feet,
            self._data,
        )
        if not self._reported:
            self.get_logger().info(f"observation length {len(vector)} of {observation_size(self._data)}")
            self._reported = True


def main() -> None:
    rclpy.init()
    node = Hold()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()
