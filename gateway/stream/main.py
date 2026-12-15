"""Long-running loop for the gateway Pi.

Refresh the machine token, upload the newest regular frame, and forward
one command to the robot.
"""

from auth import machine_token
from downlink import next_command
from robot import send_command, take_frame
from uplink import send_frame


def run() -> None:
    token = machine_token()
    send_frame(token, take_frame())
    send_command(next_command(token))
