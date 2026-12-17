import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    config = os.path.join(
        get_package_share_directory('artemis_mlx90640_driver'), 'config', 'mlx90640_driver.yaml')
    return LaunchDescription([
        Node(
            package='artemis_mlx90640_driver',
            executable='mlx90640_node',
            name='mlx90640_driver',
            parameters=[config],
            output='screen',
        ),
    ])
