"""Domain randomization applied at reset.

Ranges stay inside measurements. Friction, mass, center of mass, sensor
noise, and the command delay are the terms. Unmeasured ranges are left empty.
"""


def randomize_friction() -> None:
    return None


def randomize_mass() -> None:
    return None


def randomize_com() -> None:
    return None


def sensor_noise() -> None:
    return None


def command_delay() -> None:
    return None
