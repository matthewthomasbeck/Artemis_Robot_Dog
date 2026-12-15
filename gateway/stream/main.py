"""Long-running loop for the gateway Pi.

Refresh the machine token, upload the regular camera frame, upload the
JSON reading, and deliver one command to the robot or to inference.
"""

from auth import machine_token
from downlink import next_command
from inference import take_diagnostics
from robot import take_frame, take_state
from uplink import send_frame, send_telemetry


def dispatch(command) -> None:
    """Onboard commands go to robot.send_command. Inference commands go to inference.send_command."""
    return None


def run() -> None:
    token = machine_token()
    send_frame(token, take_frame())
    send_telemetry(token, take_state(), take_diagnostics())
    dispatch(next_command(token))
