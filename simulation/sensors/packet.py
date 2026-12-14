"""Sensor terms the stair task reads. The order is the Pico packet's policy fields.

Foot voltage is not invented. An unloaded divider sits near 0 V, and the
pressed voltage stays empty until a foot is measured.
"""

from __future__ import annotations

import sys
from pathlib import Path

_ONBOARD = Path(__file__).resolve().parents[2] / "embedded" / "onboard"
if str(_ONBOARD) not in sys.path:
    sys.path.insert(0, str(_ONBOARD))

from artemis_onboard.contract import load, policy_blockers  # noqa: E402


def term_names() -> list[str]:
    return [term["name"] for term in load()["observation"]]


def require_trainable() -> None:
    blocked = policy_blockers()
    if blocked:
        raise RuntimeError("stair policy is missing measurements:\n" + "\n".join(blocked))


def foot_voltage(in_contact: bool) -> float:
    data = load()
    if data["feet"]["pressed_voltage"] is None:
        raise RuntimeError("feet.pressed_voltage is unmeasured")
    if in_contact:
        return float(data["feet"]["pressed_voltage"])
    return float(data["feet"]["open_voltage"])
