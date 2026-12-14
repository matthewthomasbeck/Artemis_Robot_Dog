"""EduLite05 model for the Isaac Lab task.

The shaft limits are the firmware limits: 6 N·m and 430 rpm. The saturation
torque is the torque constant times the peak phase current, and the firmware
clips below that. Position-loop gains and the command delay are unmeasured,
so actuator_cfg refuses to build a training model until they are filled in.

Isaac's DC motor does not also delay the command. The task holds the position
target for command_delay_s before it reaches this actuator.
"""

from __future__ import annotations

import sys
from pathlib import Path

_ONBOARD = Path(__file__).resolve().parents[2] / "embedded" / "onboard"
if str(_ONBOARD) not in sys.path:
    sys.path.insert(0, str(_ONBOARD))

from artemis_onboard.contract import (  # noqa: E402
    load,
    policy_blockers,
    saturation_effort_nm,
    velocity_limit_rad_s,
)


def describe() -> dict:
    data = load()
    actuator = data["actuator"]
    return {
        "effort_limit_nm": actuator["effort_limit_nm"],
        "saturation_effort_nm": saturation_effort_nm(data),
        "velocity_limit_rad_s": velocity_limit_rad_s(data),
        "encoder_bits": actuator["encoder_bits"],
        "stiffness": actuator["stiffness"],
        "damping": actuator["damping"],
        "command_delay_s": actuator["command_delay_s"],
    }


def actuator_cfg():
    blocked = policy_blockers()
    missing = [item for item in blocked if item.startswith("actuator.")]
    if missing:
        raise RuntimeError("EduLite05 gains are unmeasured:\n" + "\n".join(missing))
    from isaaclab.actuators import DCMotorCfg

    data = load()
    actuator = data["actuator"]
    return DCMotorCfg(
        joint_names_expr=[".*_hip_joint", ".*_thigh_joint", ".*_calf_joint"],
        saturation_effort=saturation_effort_nm(data),
        effort_limit=actuator["effort_limit_nm"],
        velocity_limit=velocity_limit_rad_s(data),
        stiffness=actuator["stiffness"],
        damping=actuator["damping"],
    )
