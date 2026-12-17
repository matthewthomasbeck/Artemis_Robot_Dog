"""Observation groups for the stair task.

policy is the 34 numbers in simulation/policy/IO_descriptors.yaml, in that
order: joint position on the 14-bit grid, joint velocity, specific force,
angular velocity, and the four foot voltages. critic may also see stair
height, friction, and true contact forces. Only policy is exported.
"""


def policy_terms() -> None:
    return None


def critic_terms() -> None:
    return None
