import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    config = os.path.join(
        get_package_share_directory('artemis_b003503_driver'), 'config', 'b003503_driver.yaml')
    return LaunchDescription([
        Node(
            package='artemis_b003503_driver',
            executable='b003503_node',
            name='b003503_driver',
            parameters=[config],
            output='screen',
        ),
    ])
