#!/usr/bin/env python3
"""Simulated IMU for the Tejas fall-detection demo.

Replaces the real ESP32 + MPU6050 while hardware is not ready.
Publishes sensor_msgs/Imu on /imu/data at 50 Hz.

The node cycles through four phases so the demo repeats on its own:

    upright  (6 s)  gravity on +Z,       |a| = 1 g   -> tilt   0 deg
    impact   (.15 s) spike               |a| = 2.7 g -> triggers detector
    lying    (8 s)  gravity on +Y,       |a| = 1 g   -> tilt  88 deg
    recover  (4 s)  gravity back on +Z   |a| = 1 g   -> tilt   0 deg

Swap this node for the real `imu_bridge` (serial -> /imu/data) and
everything downstream keeps working unchanged.
"""

import math

import rclpy
from rclpy.node import Node
from sensor_msgs.msg import Imu

G = 9.81

# (duration_s, phase)
CYCLE = [
    (6.00, "upright"),
    (0.15, "impact"),
    (8.00, "lying"),
    (4.00, "recover"),
]


class FakeImu(Node):
    def __init__(self):
        super().__init__("fake_imu")
        self.pub = self.create_publisher(Imu, "/imu/data", 10)
        self.timer = self.create_timer(0.02, self.tick)  # 50 Hz

        self.index = 0
        self.phase_elapsed = 0.0
        self.get_logger().info("fake_imu: publishing /imu/data at 50 Hz")

    def tick(self):
        self.phase_elapsed += 0.02
        duration, phase = CYCLE[self.index]

        if self.phase_elapsed >= duration:
            self.index = (self.index + 1) % len(CYCLE)
            self.phase_elapsed = 0.0
            _, phase = CYCLE[self.index]
            self.get_logger().info(f"phase -> {phase}")

        ax, ay, az = self.accel_for(phase)

        msg = Imu()
        msg.header.stamp = self.get_clock().now().to_msg()
        msg.header.frame_id = "imu_link"
        msg.linear_acceleration.x = ax
        msg.linear_acceleration.y = ay
        msg.linear_acceleration.z = az
        msg.orientation.w = 1.0  # unused by the detector
        self.pub.publish(msg)

    @staticmethod
    def accel_for(phase):
        """Return (x, y, z) linear acceleration in m/s^2."""
        if phase == "upright":
            return (0.0, 0.0, G)
        if phase == "impact":
            # |a| = sqrt(4 + 9 + 676) ~= 26.2 m/s^2 = 2.7 g
            return (2.0, -3.0, 26.0)
        if phase == "lying":
            return (0.3, G, 0.4)
        return (0.1, 0.6, G)  # recover


def main(args=None):
    rclpy.init(args=args)
    node = FakeImu()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == "__main__":
    main()
