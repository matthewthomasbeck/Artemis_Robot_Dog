import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    config = os.path.join(
        get_package_share_directory('artemis_pico_driver'), 'config', 'pico_link.yaml')
    return LaunchDescription([
        Node(
            package='artemis_pico_driver',
            executable='pico_link_node',
            name='pico_link',
            parameters=[config],
            output='screen',
        ),
    ])
