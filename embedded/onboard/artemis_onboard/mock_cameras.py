"""Publish the three Pi cameras at the contracted size, encoding, and rate."""

from __future__ import annotations

import array

import rclpy
from rclpy.node import Node
from sensor_msgs.msg import CameraInfo, Image

from artemis_onboard.cameras import matrix
from artemis_onboard.contract import load

CAMERAS = (
    ("thermal", "thermal_image", "thermal_info", "thermal_hz"),
    ("depth", "depth_image", "depth_info", "depth_hz"),
    ("camera", "camera_image", "camera_info", "camera_hz"),
)

BYTES_PER_PIXEL = {
    "mono16": 2,
    "16UC1": 2,
    "rgb8": 3,
}


class MockCameras(Node):
    def __init__(self) -> None:
        super().__init__("mock_cameras")
        self._data = load()
        self._buffers = []
        for name, image_topic, info_topic, rate_key in CAMERAS:
            sensor = self._data["sensors"][name]
            encoding = sensor["encoding"]
            width = int(sensor["width"])
            height = int(sensor["height"])
            step = width * BYTES_PER_PIXEL[encoding]
            payload = array.array("B", bytes(step * height))
            image_pub = self.create_publisher(Image, self._data["topics"][image_topic], 10)
            info_pub = self.create_publisher(CameraInfo, self._data["topics"][info_topic], 10)
            info = CameraInfo()
            info.header.frame_id = sensor["link"]
            info.width = width
            info.height = height
            info.distortion_model = "plumb_bob"
            k = matrix(width, height, sensor.get("horizontal_fov_deg"), sensor.get("vertical_fov_deg"))
            if k is not None:
                info.k = k
                info.r = [1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0]
                info.p = [k[0], 0.0, k[2], 0.0, 0.0, k[4], k[5], 0.0, 0.0, 0.0, 1.0, 0.0]
            self._buffers.append((sensor["link"], encoding, width, height, step, payload, image_pub, info_pub, info))
            self.create_timer(1.0 / self._data["rates"][rate_key], lambda item=self._buffers[-1]: self._publish(item))
            self.get_logger().info(f"{name} {width}x{height} {encoding} on {self._data['topics'][image_topic]}")

    def _publish(self, item) -> None:
        frame, encoding, width, height, step, payload, image_pub, info_pub, info = item
        stamp = self.get_clock().now().to_msg()
        image = Image()
        image.header.stamp = stamp
        image.header.frame_id = frame
        image.height = height
        image.width = width
        image.encoding = encoding
        image.step = step
        image.data = payload
        image_pub.publish(image)
        info.header.stamp = stamp
        info_pub.publish(info)


def main() -> None:
    rclpy.init()
    node = MockCameras()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()
