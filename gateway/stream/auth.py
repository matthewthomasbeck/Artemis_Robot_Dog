"""Cognito machine login for this Pi.

A person's login stays on the EC2 API, in PHP. This token is the
gateway's permission to post the camera stream, to post the JSON
reading, and to read commands.
"""


def machine_token() -> None:
    return None
