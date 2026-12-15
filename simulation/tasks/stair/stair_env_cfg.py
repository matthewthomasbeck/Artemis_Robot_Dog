"""Compose the stair env from the body, the EduLite05 model, and the sensor model.

Physics runs faster than the policy. The policy rate is the contract control
rate, 50 Hz. This cfg refuses to build while the measured gains, the command
delay, the pressed foot voltage, and the IMU mounting are still empty.
"""


def policy_hz() -> None:
    return None


def physics_decimation() -> None:
    return None


def env_cfg() -> None:
    return None
