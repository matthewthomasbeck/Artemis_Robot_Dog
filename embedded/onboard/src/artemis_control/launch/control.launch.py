import os

from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    config_path = os.environ.get('ARTEMIS_CONFIG', '/ws/config/artemis.yaml')
    return LaunchDescription([
        Node(
            package='artemis_control',
            executable='control_node',
            name='control',
            parameters=[{
                'config_path': config_path,
                'pico_rate_topic': '/artemis/pico/rate',
                'pico_stream_topic': '/artemis/pico/stream',
            }],
            output='screen',
        ),
    ])
