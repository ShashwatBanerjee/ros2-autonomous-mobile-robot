"""
stunt_spin: scripted stunt routine.

Publishes a fixed sequence of /cmd_vel commands — no sensor input, just
a timed script (spin, pause, reverse-arc, repeat). Used for AIRena-style
demo runs.
"""

import rclpy
from rclpy.node import Node
from geometry_msgs.msg import Twist

# Each step: (linear.x, angular.z, duration_seconds)
ROUTINE = [
    (0.0, 2.0, 2.0),   # spin in place
    (0.0, 0.0, 0.5),   # pause
    (0.6, 0.0, 1.0),   # dash forward
    (0.0, -2.0, 2.0),  # spin the other way
    (0.0, 0.0, 0.5),   # pause
    (-0.5, 0.0, 1.0),  # reverse
]


class StuntSpin(Node):
    def __init__(self):
        super().__init__('stunt_spin')
        self.cmd_pub = self.create_publisher(Twist, 'cmd_vel', 10)
        self.step_index = 0
        self.step_elapsed = 0.0

        self.tick_period = 0.1  # seconds
        self.timer = self.create_timer(self.tick_period, self.tick)
        self.get_logger().info('stunt_spin started — Ctrl+C to stop')

    def tick(self):
        if self.step_index >= len(ROUTINE):
            self.step_index = 0  # loop the routine

        linear_x, angular_z, duration = ROUTINE[self.step_index]

        cmd = Twist()
        cmd.linear.x = linear_x
        cmd.angular.z = angular_z
        self.cmd_pub.publish(cmd)

        self.step_elapsed += self.tick_period
        if self.step_elapsed >= duration:
            self.step_elapsed = 0.0
            self.step_index += 1

    def destroy_node(self):
        self.cmd_pub.publish(Twist())
        super().destroy_node()


def main(args=None):
    rclpy.init(args=args)
    node = StuntSpin()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == '__main__':
    main()
