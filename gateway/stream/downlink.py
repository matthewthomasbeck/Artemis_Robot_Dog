"""Read one operator command from cloud/backend.

Desktop model results never arrive on this path. Those stay on the
gateway network, between inference and the robot.
"""


def next_command(token) -> None:
    return None
