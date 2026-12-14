"""Read the Pico's USB serial stream and publish the contracted topics.

The Pico is the listener. This node sends STREAM and does not sample the chips.
"""

from __future__ import annotations

import os
import termios

import rclpy
from rclpy.node import Node
from sensor_msgs.msg import Imu, Range
from std_msgs.msg import Float64MultiArray, MultiArrayDimension

from artemis_onboard.contract import load
from artemis_onboard.observation import imu_si, urdf_rpy
from artemis_onboard.pico_protocol import Parser, Pong, Snap, Status


def _raw_serial(path: str) -> int:
    fd = os.open(path, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    attrs = termios.tcgetattr(fd)
    attrs[0] = 0
    attrs[1] = 0
    attrs[2] = termios.CLOCAL | termios.CREAD | termios.CS8
    attrs[3] = 0
    attrs[6][termios.VMIN] = 0
    attrs[6][termios.VTIME] = 0
    termios.tcsetattr(fd, termios.TCSANOW, attrs)
    return fd


class PicoLink(Node):
    def __init__(self) -> None:
        super().__init__("pico_link")
        self.declare_parameter("port", "")
        self._data = load()
        self._parser = Parser()
        self._fd = None
        self._imu_rpy = urdf_rpy(self._data["sensors"]["imu"]["joint"])
        topics = self._data["topics"]
        self._imu = self.create_publisher(Imu, topics["imu"], 10)
        self._feet = self.create_publisher(Float64MultiArray, topics["feet"], 10)
        self._range = self.create_publisher(Range, topics["range"], 10)
        self.create_timer(0.005, self._poll)
        port = self.get_parameter("port").get_parameter_value().string_value
        if port:
            self._open(port)
        else:
            self.get_logger().error("pico port parameter is empty")

    def _open(self, path: str) -> None:
        self._fd = _raw_serial(path)
        os.write(self._fd, b"PING\nSTREAM 1\n")
        self.get_logger().info(f"streaming from {path}")

    def _poll(self) -> None:
        if self._fd is None:
            return
        try:
            chunk = os.read(self._fd, 4096)
        except BlockingIOError:
            return
        if not chunk:
            return
        for message in self._parser.feed(chunk.decode("ascii", errors="ignore")):
            if isinstance(message, Snap):
                self._publish_snap(message)
            elif isinstance(message, Pong):
                expected = self._data["firmware"]["version"]
                if message.version != expected:
                    self.get_logger().error(f"pico version {message.version}, contract says {expected}")
            elif isinstance(message, Status):
                self.get_logger().info("pico " + " ".join(f"{k}={v}" for k, v in message.states.items()))

    def _publish_snap(self, snap: Snap) -> None:
        stamp = self.get_clock().now().to_msg()
        acc, gyro = imu_si(
            snap.ax_g,
            snap.ay_g,
            snap.az_g,
            snap.gx_dps,
            snap.gy_dps,
            snap.gz_dps,
            float(self._data["gravity_m_s2"]),
            self._imu_rpy,
        )
        imu = Imu()
        imu.header.stamp = stamp
        imu.header.frame_id = self._data["sensors"]["imu"]["link"]
        imu.orientation_covariance[0] = -1.0
        imu.linear_acceleration.x = acc[0]
        imu.linear_acceleration.y = acc[1]
        imu.linear_acceleration.z = acc[2]
        imu.angular_velocity.x = gyro[0]
        imu.angular_velocity.y = gyro[1]
        imu.angular_velocity.z = gyro[2]
        self._imu.publish(imu)

        order = self._data["feet"]["order"]
        feet = Float64MultiArray()
        feet.layout.dim = [MultiArrayDimension(label=",".join(order), size=len(order), stride=len(order))]
        feet.data = list(snap.volts)
        self._feet.publish(feet)

        if snap.has_range:
            reading = Range()
            reading.header.stamp = stamp
            reading.header.frame_id = self._data["sensors"]["tfluna"]["link"]
            reading.radiation_type = Range.INFRARED
            reading.range = snap.dist_cm / 100.0
            self._range.publish(reading)


def main() -> None:
    rclpy.init()
    node = PicoLink()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()
