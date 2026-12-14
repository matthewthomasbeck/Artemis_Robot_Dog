"""Load the shared description contract and expand the joint table."""

from __future__ import annotations

import os
from functools import lru_cache
from pathlib import Path

import yaml

ROOT_ENV = "ARTEMIS_ROOT"


def repo_root() -> Path:
    env = os.environ.get(ROOT_ENV)
    if env:
        return Path(env)
    here = Path(__file__).resolve()
    for parent in here.parents:
        if (parent / "mechanical" / "description" / "contract.yaml").is_file():
            return parent
    raise FileNotFoundError("mechanical/description/contract.yaml")


def contract_path() -> Path:
    return repo_root() / "mechanical" / "description" / "contract.yaml"


@lru_cache(maxsize=1)
def load() -> dict:
    with contract_path().open() as handle:
        return yaml.safe_load(handle)


def joint_records(contract: dict | None = None) -> list[dict]:
    """Actuated joints in URDF order. That order is the CAN id order."""
    data = contract if contract is not None else load()
    records = []
    can_id = 1
    for leg in data["legs"]["order"]:
        parent = "base_link"
        for joint in data["legs"]["chain"]:
            child = f"{leg}_{joint['suffix']}"
            records.append(
                {
                    "name": f"{leg}_{joint['suffix']}_joint",
                    "can_id": can_id,
                    "parent": parent,
                    "child": child,
                    "axis": list(joint["axis"]),
                    "role": joint["role"],
                    "leg": leg,
                    "suffix": joint["suffix"],
                }
            )
            can_id += 1
            parent = child
    return records


def joint_names(contract: dict | None = None) -> list[str]:
    return [record["name"] for record in joint_records(contract)]


def foot_order(contract: dict | None = None) -> list[str]:
    data = contract if contract is not None else load()
    return list(data["feet"]["order"])


def topic(name: str, contract: dict | None = None) -> str:
    data = contract if contract is not None else load()
    return data["topics"][name]


def velocity_limit_rad_s(contract: dict | None = None) -> float:
    data = contract if contract is not None else load()
    rpm = data["actuator"]["no_load_rpm"]
    return rpm * 2.0 * 3.141592653589793 / 60.0


def saturation_effort_nm(contract: dict | None = None) -> float:
    """Electromagnetic torque at peak phase current, before the 6 N·m firmware clip."""
    data = contract if contract is not None else load()
    actuator = data["actuator"]
    return round(actuator["torque_constant_nm_per_a"] * actuator["phase_current_peak_a"], 4)


def observation_size(contract: dict | None = None) -> int:
    data = contract if contract is not None else load()
    return sum(term["size"] for term in data["observation"])


def default_joint_position(contract: dict | None = None) -> list[float]:
    data = contract if contract is not None else load()
    names = joint_names(data)
    raw = data["action"]["default_joint_pos_rad"]
    if isinstance(raw, (int, float)):
        return [float(raw)] * len(names)
    return [float(raw[name]) for name in names]


def resolved_lengths(contract: dict | None = None) -> dict[str, tuple[float, bool]]:
    """Return each length and whether it is still a placeholder."""
    data = contract if contract is not None else load()
    geometry = data["geometry"]
    placeholder = geometry["placeholder"]
    resolved = {
        "hip_spacing_x_m": (float(geometry["hip_spacing_x_m"]), False),
    }
    for key in ("hip_spacing_y_m", "abduction_link_m", "thigh_length_m", "calf_length_m"):
        if geometry[key] is None:
            resolved[key] = (float(placeholder[key]), True)
        else:
            resolved[key] = (float(geometry[key]), False)
    return resolved


def policy_blockers(contract: dict | None = None) -> list[str]:
    """Measurements the stair policy must not train without."""
    data = contract if contract is not None else load()
    blocked = []
    geometry = data["geometry"]
    for key in ("hip_spacing_y_m", "abduction_link_m", "thigh_length_m", "calf_length_m"):
        if geometry[key] is None:
            blocked.append(f"geometry.{key}")
    if data["joints"]["angle_limit_rad"] is None:
        blocked.append("joints.angle_limit_rad")
    if not data["inertia"]["from_cad"]:
        blocked.append("inertia.from_cad")
    actuator = data["actuator"]
    for key in ("stiffness", "damping", "command_delay_s"):
        if actuator[key] is None:
            blocked.append(f"actuator.{key}")
    if data["feet"]["pressed_voltage"] is None:
        blocked.append("feet.pressed_voltage")
    for name, sensor in data["sensors"].items():
        if sensor.get("in_policy") and sensor.get("extrinsics") != "urdf":
            blocked.append(f"sensors.{name}.extrinsics")
    return blocked


def io_descriptor_document(contract: dict | None = None) -> dict:
    data = contract if contract is not None else load()
    names = joint_names(data)
    terms = []
    for term in data["observation"]:
        entry = {
            "name": term["name"],
            "size": term["size"],
            "units": term["units"],
            "scale": 1.0,
        }
        if term["name"] in ("joint_pos", "joint_vel"):
            entry["names"] = names
        if term["name"] == "foot_voltage":
            entry["names"] = foot_order(data)
        if "frame" in term:
            entry["frame"] = term["frame"]
        terms.append(entry)
    return {
        "observations": terms,
        "actions": [
            {
                "name": data["action"]["name"],
                "units": data["action"]["units"],
                "names": names,
                "scale": 1.0,
            }
        ],
    }


def env_document(contract: dict | None = None) -> dict:
    data = contract if contract is not None else load()
    actuator = data["actuator"]
    return {
        "control_hz": data["rates"]["control_hz"],
        "joint_state_hz": data["rates"]["joint_state_hz"],
        "snap_hz": data["rates"]["snap_hz"],
        "gravity_m_s2": data["gravity_m_s2"],
        "effort_limit_nm": actuator["effort_limit_nm"],
        "saturation_effort_nm": saturation_effort_nm(data),
        "saturation_effort_source": "torque_constant_nm_per_a * phase_current_peak_a",
        "velocity_limit_rad_s": velocity_limit_rad_s(data),
        "no_load_rpm": actuator["no_load_rpm"],
        "no_load_tolerance": actuator["no_load_tolerance"],
        "continuous_torque_nm": actuator["continuous_torque_nm"],
        "continuous_speed_rpm": actuator["continuous_speed_rpm"],
        "encoder_bits": actuator["encoder_bits"],
        "gear_ratio": actuator["gear_ratio"],
        "stiffness": actuator["stiffness"],
        "damping": actuator["damping"],
        "command_delay_s": actuator["command_delay_s"],
        "default_joint_pos_rad": default_joint_position(data),
        "joint_names": joint_names(data),
    }
