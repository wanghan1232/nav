#!/usr/bin/env python3
"""Expose Super-LIO IMU odometry as Nav2 robot odometry.

This bridge assumes the IMU frame and base_link have the same origin and axes,
and that the robot remains level.
"""

from copy import deepcopy
from math import atan2, cos, sin

import rclpy
from geometry_msgs.msg import TransformStamped
from nav_msgs.msg import Odometry
from rclpy.node import Node
from tf2_ros import TransformBroadcaster


class SuperLioNavBridge(Node):
    def __init__(self):
        super().__init__('super_lio_nav_bridge')
        self.declare_parameter('robot_frame', 'base_link')
        self.robot_frame = self.get_parameter('robot_frame').value
        self.publisher = self.create_publisher(Odometry, '/Odometry', 10)
        self.broadcaster = TransformBroadcaster(self)
        self.subscription = self.create_subscription(
            Odometry, '/lio/imu/odom', self.on_odometry, 10)

    def on_odometry(self, source):
        odom = to_nav_odometry(source, self.robot_frame)
        position = odom.pose.pose.position
        orientation = odom.pose.pose.orientation

        self.publisher.publish(odom)
        transform = TransformStamped()
        transform.header = odom.header
        transform.child_frame_id = self.robot_frame
        transform.transform.translation.x = position.x
        transform.transform.translation.y = position.y
        transform.transform.translation.z = position.z
        transform.transform.rotation = orientation
        self.broadcaster.sendTransform(transform)


def to_nav_odometry(source, robot_frame):
    """Express Super-LIO's world-frame linear velocity in the robot frame."""
    odom = deepcopy(source)
    odom.header.frame_id = 'odom'
    odom.child_frame_id = robot_frame

    orientation = source.pose.pose.orientation
    yaw = atan2(
        2 * (orientation.w * orientation.z + orientation.x * orientation.y),
        1 - 2 * (orientation.y ** 2 + orientation.z ** 2),
    )
    vx = source.twist.twist.linear.x
    vy = source.twist.twist.linear.y
    odom.twist.twist.linear.x = cos(yaw) * vx + sin(yaw) * vy
    odom.twist.twist.linear.y = -sin(yaw) * vx + cos(yaw) * vy
    return odom


def main():
    rclpy.init()
    node = SuperLioNavBridge()
    try:
        rclpy.spin(node)
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == '__main__':
    main()
