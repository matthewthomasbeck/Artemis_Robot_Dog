"""Bring up the Artemis graph.

Cameras and actuators are mocked until those drivers exist. Pass pico:=true
and pico_port:=/dev/serial/by-id/usb-Raspberry_Pi_Pico_... to read a real Pico.
robot_state_publisher is remapped onto /artemis/joint_states. Isaac Sim publishes
that same topic and should be the only other TF source, and not at the same time.
"""

from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, OpaqueFunction
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node

from artemis_onboard.contract import load, repo_root


def _nodes(context):
    data = load()
    urdf = (repo_root() / "mechanical" / "description" / "urdf" / "artemis.urdf").read_text()
    use_pico = LaunchConfiguration("pico").perform(context) == "true"
    port = LaunchConfiguration("pico_port").perform(context)
    nodes = [
        Node(
            package="robot_state_publisher",
            executable="robot_state_publisher",
            output="screen",
            parameters=[{"robot_description": urdf}],
            remappings=[("/joint_states", data["topics"]["joint_states"])],
        ),
        Node(package="artemis_onboard", executable="mock_cameras", output="screen"),
        Node(package="artemis_onboard", executable="mock_actuators", output="screen"),
        Node(package="artemis_onboard", executable="hold", output="screen"),
    ]
    if use_pico:
        nodes.append(
            Node(
                package="artemis_onboard",
                executable="pico_link",
                output="screen",
                parameters=[{"port": port}],
            )
        )
    else:
        nodes.append(Node(package="artemis_onboard", executable="mock_pico", output="screen"))
    return nodes


def generate_launch_description():
    return LaunchDescription(
        [
            DeclareLaunchArgument("pico", default_value="false"),
            DeclareLaunchArgument("pico_port", default_value=""),
            OpaqueFunction(function=_nodes),
        ]
    )
