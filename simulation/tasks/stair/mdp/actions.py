"""Absolute joint-position targets for the twelve actuated joints.

Scale is 1 and the order is the URDF order. The target waits for
command_delay_s before it reaches the DC motor. That delay is the real
drive's delay. The motor model does not add a second one.
"""


def joint_position_action() -> None:
    return None


def delay_steps() -> None:
    return None
