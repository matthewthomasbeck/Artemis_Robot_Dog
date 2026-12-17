"""LAN link to embedded/onboard.

The robot pushes the regular camera frame and the sensor and actuator
reading. It accepts a command whose target is onboard. The ROS graph
stays on the robot.
"""


def take_frame() -> None:
    return None


def take_state() -> None:
    return None


def send_command(command) -> None:
    return None
