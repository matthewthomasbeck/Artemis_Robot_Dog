"""LAN link to inference/.

The desktop pushes diagnostics here and accepts a command whose target
is inference. Model frames cross this network in the kernel, and this
process stays off that path.
"""


def take_diagnostics() -> None:
    return None


def send_command(command) -> None:
    return None
