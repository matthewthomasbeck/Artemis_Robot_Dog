"""Stand in for the CANable. Position targets become quantized joint state.

This node does not simulate the EduLite05. The torque-speed model lives in
simulation/actuators/edulite05.py. Both sides share the 14-bit encoder grid.
"""

from __future__ import annotations

import rclpy
from rclpy.node import Node
from sensor_msgs.msg import JointState

from artemis_onboard.contract import default_joint_position, joint_names, load
from artemis_onboard.observation import quantize_position


class MockActuators(Node):
    def __init__(self) -> None:
        super().__init__("mock_actuators")
        self._data = load()
        self._names = joint_names(self._data)
        bits = self._data["actuator"]["encoder_bits"]
        self._bits = bits
        self._target = [quantize_position(value, bits) for value in default_joint_position(self._data)]
        topics = self._data["topics"]
        self._pub = self.create_publisher(JointState, topics["joint_states"], 10)
        self.create_subscription(JointState, topics["joint_command"], self._on_command, 10)
        self.create_timer(1.0 / self._data["rates"]["joint_state_hz"], self._publish)
        self.get_logger().info("mock actuators: encoder grid only, no torque model")

    def _on_command(self, msg: JointState) -> None:
        if not msg.position:
            return
        target = list(self._target)
        if msg.name:
            index = {name: i for i, name in enumerate(msg.name)}
            for i, name in enumerate(self._names):
                slot = index.get(name)
                if slot is not None and slot < len(msg.position):
                    target[i] = quantize_position(msg.position[slot], self._bits)
        elif len(msg.position) == len(self._names):
            target = [quantize_position(value, self._bits) for value in msg.position]
        else:
            return
        self._target = target

    def _publish(self) -> None:
        msg = JointState()
        msg.header.stamp = self.get_clock().now().to_msg()
        msg.header.frame_id = "base_link"
        msg.name = self._names
        msg.position = list(self._target)
        msg.velocity = [0.0] * len(self._names)
        msg.effort = [0.0] * len(self._names)
        self._pub.publish(msg)


def main() -> None:
    rclpy.init()
    node = MockActuators()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()
