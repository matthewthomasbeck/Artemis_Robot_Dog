"""LAN link to embedded/onboard.

The robot pushes one regular frame here and accepts one command back.
The ROS graph stays on the robot. Desktop inference frames cross this
network in the kernel, and this process stays off that path.
"""


def take_frame() -> None:
    return None


def send_command(command) -> None:
    return None
