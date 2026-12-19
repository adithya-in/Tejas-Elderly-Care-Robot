from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    return LaunchDescription(
        [
            Node(
                package="tejas_sensors",
                executable="fake_imu",
                name="fake_imu",
                output="screen",
            ),
            Node(
                package="tejas_sensors",
                executable="fall_detector",
                name="fall_detector",
                output="screen",
                parameters=[{"impact_g": 2.0, "tilt_deg": 60.0}],
            ),
            Node(
                package="tejas_sensors",
                executable="care_logic",
                name="care_logic",
                output="screen",
            ),
        ]
    )
