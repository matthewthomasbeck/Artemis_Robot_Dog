import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    config = os.path.join(
        get_package_share_directory('artemis_edulite_driver'), 'config', 'edulite_driver.yaml')
    return LaunchDescription([
        Node(
            package='artemis_edulite_driver',
            executable='edulite_node',
            name='edulite_driver',
            parameters=[config],
            output='screen',
        ),
    ])
