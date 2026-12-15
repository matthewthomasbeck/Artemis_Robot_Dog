"""Cognito machine login for this Pi.

A person's login stays on the EC2 API, in PHP. This token is only the
gateway's permission to post a frame and to read commands.
"""


def machine_token() -> None:
    return None
