"""Build the stair-policy vector in the contract's order.

Joint position is the 14-bit encoder count, expressed in radians.
Linear acceleration is specific force in the base frame, in m/s^2.
"""

from __future__ import annotations

import math
import xml.etree.ElementTree as ET

from artemis_onboard.contract import joint_names, load, observation_size, repo_root


def quantize_position(radians: float, bits: int = 14) -> float:
    step = (2.0 * math.pi) / (1 << bits)
    wrapped = (radians + math.pi) % (2.0 * math.pi) - math.pi
    return round(wrapped / step) * step


def urdf_rpy(joint_name: str):
    path = repo_root() / "mechanical" / "description" / "urdf" / "artemis.urdf"
    root = ET.parse(path).getroot()
    for joint in root.findall("joint"):
        if joint.get("name") != joint_name:
            continue
        origin = joint.find("origin")
        if origin is None:
            return (0.0, 0.0, 0.0)
        return tuple(float(part) for part in origin.get("rpy", "0 0 0").split())
    raise KeyError(joint_name)


def rotate_rpy(vector, roll: float, pitch: float, yaw: float):
    """URDF fixed-axis rpy: R = Rz(yaw) Ry(pitch) Rx(roll)."""
    x, y, z = vector
    cx, sx = math.cos(roll), math.sin(roll)
    y, z = cx * y - sx * z, sx * y + cx * z
    cy, sy = math.cos(pitch), math.sin(pitch)
    x, z = cy * x + sy * z, -sy * x + cy * z
    cz, sz = math.cos(yaw), math.sin(yaw)
    x, y = cz * x - sz * y, sz * x + cz * y
    return (x, y, z)


def imu_si(ax_g, ay_g, az_g, gx_dps, gy_dps, gz_dps, gravity_m_s2, rpy=(0.0, 0.0, 0.0)):
    acc = rotate_rpy(
        (ax_g * gravity_m_s2, ay_g * gravity_m_s2, az_g * gravity_m_s2),
        rpy[0],
        rpy[1],
        rpy[2],
    )
    gyro = rotate_rpy(
        (math.radians(gx_dps), math.radians(gy_dps), math.radians(gz_dps)),
        rpy[0],
        rpy[1],
        rpy[2],
    )
    return acc, gyro


def build(joint_pos, joint_vel, lin_acc, ang_vel, foot_voltage, contract: dict | None = None):
    data = contract if contract is not None else load()
    names = joint_names(data)
    bits = data["actuator"]["encoder_bits"]
    if len(joint_pos) != len(names) or len(joint_vel) != len(names):
        raise ValueError(f"expected {len(names)} joints")
    if len(lin_acc) != 3 or len(ang_vel) != 3:
        raise ValueError("IMU vectors are length 3")
    if len(foot_voltage) != len(data["feet"]["order"]):
        raise ValueError("foot voltage does not match feet.order")
    position = [quantize_position(value, bits) for value in joint_pos]
    vector = [*position, *list(joint_vel), *list(lin_acc), *list(ang_vel), *list(foot_voltage)]
    if len(vector) != observation_size(data):
        raise ValueError(f"observation is length {len(vector)}, contract says {observation_size(data)}")
    return vector
