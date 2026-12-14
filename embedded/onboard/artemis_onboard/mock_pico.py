"""Publish the Pico topics from the contract, with no hardware attached."""

from __future__ import annotations

import math

import rclpy
from rclpy.node import Node
from sensor_msgs.msg import Imu, LaserScan, Range
from std_msgs.msg import Float64MultiArray, MultiArrayDimension

from artemis_onboard.contract import load


class MockPico(Node):
    def __init__(self) -> None:
        super().__init__("mock_pico")
        self._data = load()
        topics = self._data["topics"]
        self._imu = self.create_publisher(Imu, topics["imu"], 10)
        self._feet = self.create_publisher(Float64MultiArray, topics["feet"], 10)
        self._range = self.create_publisher(Range, topics["range"], 10)
        self._scan = self.create_publisher(LaserScan, topics["scan"], 10)
        period = 1.0 / self._data["rates"]["snap_hz"]
        self.create_timer(period, self._publish_snap)
        self.create_timer(1.0 / self._data["rates"]["scan_hz"], self._publish_scan)
        self.get_logger().info("mock pico: rest specific force is +1 g on base z, feet at open voltage")

    def _publish_snap(self) -> None:
        stamp = self.get_clock().now().to_msg()
        gravity = float(self._data["gravity_m_s2"])
        imu = Imu()
        imu.header.stamp = stamp
        imu.header.frame_id = self._data["sensors"]["imu"]["link"]
        imu.orientation_covariance[0] = -1.0
        imu.linear_acceleration.z = gravity
        self._imu.publish(imu)

        feet = Float64MultiArray()
        order = self._data["feet"]["order"]
        feet.layout.dim = [MultiArrayDimension(label=",".join(order), size=len(order), stride=len(order))]
        feet.data = [float(self._data["feet"]["open_voltage"])] * len(order)
        self._feet.publish(feet)

        reading = Range()
        reading.header.stamp = stamp
        reading.header.frame_id = self._data["sensors"]["tfluna"]["link"]
        reading.radiation_type = Range.INFRARED
        reading.range = 0.0
        self._range.publish(reading)

    def _publish_scan(self) -> None:
        scan = LaserScan()
        scan.header.stamp = self.get_clock().now().to_msg()
        scan.header.frame_id = self._data["sensors"]["lidar"]["link"]
        scan.angle_min = -math.pi
        scan.angle_max = math.pi
        scan.scan_time = 1.0 / self._data["rates"]["scan_hz"]
        self._scan.publish(scan)


def main() -> None:
    rclpy.init()
    node = MockPico()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()
