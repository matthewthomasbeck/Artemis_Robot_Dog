import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    config = os.path.join(
        get_package_share_directory('artemis_d430_driver'), 'config', 'd430_driver.yaml')
    return LaunchDescription([
        Node(
            package='artemis_d430_driver',
            executable='d430_node',
            name='d430_driver',
            parameters=[config],
            output='screen',
        ),
    ])
