#!/usr/bin/env python3
"""Deterministic fall detector.

Deliberately NOT machine learning. Safety-critical actions must never
depend on a model's mood -- this is auditable threshold logic.

Rules
-----
1. IMPACT : |accel| > impact_g        (default 2.0 g)
2. LYING  : tilt from vertical > tilt_deg   (default 60 deg)
3. FALL   : rule 2 satisfied within WINDOW_S of rule 1

Tilt is derived from the accelerometer alone:
    tilt = acos(az / |a|)
  upright -> az ~= |a| -> 0 deg
  lying   -> az ~=  0  -> 90 deg
No quaternion maths, no extra dependencies.

Publishes std_msgs/String on /sos.
"""

import math

import rclpy
from rclpy.node import Node
from sensor_msgs.msg import Imu
from std_msgs.msg import String

G = 9.81
WINDOW_S = 2.0


class FallDetector(Node):
    def __init__(self):
        super().__init__("fall_detector")
        self.create_subscription(Imu, "/imu/data", self.on_imu, 10)
        self.sos_pub = self.create_publisher(String, "/sos", 10)

        self.declare_parameter("impact_g", 2.0)
        self.declare_parameter("tilt_deg", 60.0)

        self.last_impact = None  # seconds, or None
        self.get_logger().info("fall_detector: watching /imu/data")

    def on_imu(self, msg):
        a = msg.linear_acceleration
        mag = math.sqrt(a.x * a.x + a.y * a.y + a.z * a.z)
        if mag < 1e-6:
            return

        now = self.get_clock().now().nanoseconds / 1e9
        impact_g = self.get_parameter("impact_g").value
        tilt_deg = self.get_parameter("tilt_deg").value

        # --- rule 1: impact ---------------------------------------------
        if mag > impact_g * G:
            # Debounce: log once per impact burst, not once per sample.
            if self.last_impact is None or (now - self.last_impact) > WINDOW_S:
                self.get_logger().warn(f"impact detected: {mag / G:.1f} g")
            self.last_impact = now
            return

        if self.last_impact is None:
            return

        # --- window expired? --------------------------------------------
        if now - self.last_impact > WINDOW_S:
            self.get_logger().info("impact window expired, no fall")
            self.last_impact = None
            return

        # --- rule 2: still lying down? ----------------------------------
        tilt = math.degrees(math.acos(max(-1.0, min(1.0, a.z / mag))))

        if tilt > tilt_deg:
            self.last_impact = None
            text = f"FALL detected (tilt={tilt:.0f} deg after impact)"
            self.sos_pub.publish(String(data=text))
            self.get_logger().error(f"SOS -> {text}")


def main(args=None):
    rclpy.init(args=args)
    node = FallDetector()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == "__main__":
    main()
