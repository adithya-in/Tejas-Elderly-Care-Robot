#!/usr/bin/env python3
"""Tejas — ROS 2 <-> ESP32 servo hub bridge (USB serial).

Topics
  /arm/command  (std_msgs/String)  -> newline-terminated command sent to the ESP
  /esp/status   (std_msgs/String)  -> every line the ESP prints (PONG, JSON, OK ...)

ESP serial protocol (see servo_webconfig.ino):
  PING | STATUS | MOVE <i> <deg> [dur] | POSE <5 angles> [dur] | CENTER [dur]
  PLAY | LOOP | STOP | CAPTURE <dur> <hold> | DEL <i> | CLEAR | SEQ

Params
  port (str)  default /dev/ttyUSB0
  baud (int)  default 115200
  heartbeat (double)  seconds between status polls, default 2.0
"""

import threading
import time

import rclpy
from rclpy.node import Node
from std_msgs.msg import String

try:
    import serial
except ImportError:  # pragma: no cover
    serial = None


class EspBridge(Node):
    def __init__(self):
        super().__init__("esp_bridge")

        self.declare_parameter("port", "/dev/ttyUSB0")
        self.declare_parameter("baud", 115200)
        self.declare_parameter("heartbeat", 2.0)

        port = self.get_parameter("port").value
        baud = self.get_parameter("baud").value
        self.heartbeat = float(self.get_parameter("heartbeat").value)

        self.pub = self.create_publisher(String, "/esp/status", 10)
        self.create_subscription(String, "/arm/command", self.on_command, 10)

        self.ser = None
        self.rx = b""
        self.tx_lock = threading.Lock()
        self.last_tx = 0.0

        if serial is None:
            self.get_logger().error("pyserial not installed (pip install pyserial)")
            return

        try:
            self.ser = serial.Serial(port, int(baud), timeout=0.05)
            # On a CP2102 ESP32 dev board asserting DTR/RTS resets the chip.
            # Release both so it boots normally, then wait for the boot banner.
            self.ser.setDTR(False)
            self.ser.setRTS(False)
        except Exception as e:  # noqa: BLE001
            self.get_logger().error(f"cannot open {port}: {e}")
            return

        self.get_logger().info(f"opened {port} @ {baud}, waiting for ESP boot ...")
        time.sleep(3.0)
        self.ser.reset_input_buffer()
        self.send_line("PING")

        self.create_timer(0.05, self.poll)

    # ---------- Pi -> ESP ----------

    def send_line(self, text: str) -> bool:
        if self.ser is None:
            return False
        with self.tx_lock:
            try:
                self.ser.write((text.strip() + "\n").encode())
                self.last_tx = time.time()
                return True
            except Exception as e:  # noqa: BLE001
                self.get_logger().warn(f"serial write failed: {e}")
                return False

    def on_command(self, msg: String):
        cmd = msg.data.strip()
        if not cmd:
            return
        self.get_logger().info(f"-> ESP: {cmd}")
        self.send_line(cmd)

    # ---------- ESP -> Pi ----------

    def poll(self):
        if self.ser is None:
            return
        try:
            chunk = self.ser.read(256)
        except Exception as e:  # noqa: BLE001
            self.get_logger().warn(f"serial read failed: {e}")
            return

        if chunk:
            self.rx += chunk
            while b"\n" in self.rx:
                line, self.rx = self.rx.split(b"\n", 1)
                text = line.decode("utf-8", "replace").strip().replace("\r", "")
                if text:
                    self.pub.publish(String(data=text))

        now = time.time()
        if now - self.last_tx > self.heartbeat:
            self.send_line("STATUS")


def main(args=None):
    rclpy.init(args=args)
    node = EspBridge()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        if node.ser is not None:
            try:
                node.ser.close()
            except Exception:  # noqa: BLE001
                pass
        node.destroy_node()
        rclpy.shutdown()


if __name__ == "__main__":
    main()
