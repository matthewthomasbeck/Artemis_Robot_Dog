import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    config = os.path.join(
        get_package_share_directory('artemis_ncs2_driver'), 'config', 'ncs2_driver.yaml')
    return LaunchDescription([
        Node(
            package='artemis_ncs2_driver',
            executable='ncs2_node',
            name='ncs2_driver',
            parameters=[config],
            output='screen',
        ),
    ])
