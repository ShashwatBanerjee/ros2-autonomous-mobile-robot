"""
random_walk: reactive obstacle-avoidance behavior.

Subscribes to /ultrasonic_range (published by the ESP32 firmware) and
publishes /cmd_vel: drives forward while the path is clear, stops and
turns away when something gets close, then resumes.
"""

import rclpy
from rclpy.node import Node
from geometry_msgs.msg import Twist
from sensor_msgs.msg import Range

STOP_DISTANCE_M = 0.15   # below this: stop and turn
SLOW_DISTANCE_M = 0.35   # below this: caution speed

CRUISE_SPEED = 0.6       # linear.x while clear (robot units, not m/s-calibrated)
CAUTION_SPEED = 0.3
TURN_RATE = 1.2          # angular.z while avoiding


class RandomWalk(Node):
    def __init__(self):
        super().__init__('random_walk')
        self.latest_range = None

        self.range_sub = self.create_subscription(
            Range, 'ultrasonic_range', self.range_callback, 10)
        self.cmd_pub = self.create_publisher(Twist, 'cmd_vel', 10)

        self.timer = self.create_timer(0.1, self.control_loop)  # 10 Hz
        self.get_logger().info('random_walk started — Ctrl+C to stop')

    def range_callback(self, msg: Range):
        self.latest_range = msg.range

    def control_loop(self):
        cmd = Twist()

        if self.latest_range is None:
            # No reading yet — creep forward cautiously rather than sitting still.
            cmd.linear.x = CAUTION_SPEED
        elif self.latest_range < STOP_DISTANCE_M:
            cmd.linear.x = 0.0
            cmd.angular.z = TURN_RATE  # pivot away; flip sign for a search pattern
        elif self.latest_range < SLOW_DISTANCE_M:
            cmd.linear.x = CAUTION_SPEED
        else:
            cmd.linear.x = CRUISE_SPEED

        self.cmd_pub.publish(cmd)

    def destroy_node(self):
        # Stop the robot on shutdown instead of leaving the last command latched.
        self.cmd_pub.publish(Twist())
        super().destroy_node()


def main(args=None):
    rclpy.init(args=args)
    node = RandomWalk()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == '__main__':
    main()
