#!/usr/bin/env python3
"""Care logic -- what Tejas does when an SOS arrives.

This is the node that would, in the real robot:
  * sound the local siren
  * speak to the user via TTS
  * queue a caregiver alert for when connectivity returns
  * write the event to the local log

Here it prints all four so you can see the sequence.
"""

import rclpy
from rclpy.node import Node
from std_msgs.msg import String


class CareLogic(Node):
    def __init__(self):
        super().__init__("care_logic")
        self.create_subscription(String, "/sos", self.on_sos, 10)
        self.events = 0
        self.get_logger().info("care_logic: armed, waiting for /sos")

    def on_sos(self, msg):
        self.events += 1
        log = self.get_logger()
        log.error("-" * 62)
        log.error(f"EVENT #{self.events}: {msg.data}")
        log.error("  [1] local siren       : ON")
        log.error("  [2] speech            : 'I detected a fall. Are you alright?'")
        log.error("  [3] caregiver alert   : queued (sends when online)")
        log.error("  [4] event log         : written")
        log.error("-" * 62)


def main(args=None):
    rclpy.init(args=args)
    node = CareLogic()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == "__main__":
    main()
