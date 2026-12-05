"""Check the odometry frame conversion used by the Nav2 bridge."""

import importlib.util
from math import sqrt
from pathlib import Path

import pytest
from nav_msgs.msg import Odometry


BRIDGE_PATH = Path(__file__).resolve().parents[1] / 'src/super_lio_nav_bridge.py'
spec = importlib.util.spec_from_file_location('super_lio_nav_bridge', BRIDGE_PATH)
bridge = importlib.util.module_from_spec(spec)
spec.loader.exec_module(bridge)


def test_world_velocity_is_rotated_into_base_link():
    source = Odometry()
    source.header.frame_id = 'world'
    source.header.stamp.sec = 42
    source.pose.pose.position.x = 3.0
    source.pose.pose.orientation.z = sqrt(0.5)
    source.pose.pose.orientation.w = sqrt(0.5)
    source.twist.twist.linear.x = 1.0
    source.twist.twist.angular.z = 0.4

    odom = bridge.to_nav_odometry(source, 'base_link')

    assert odom.header.frame_id == 'odom'
    assert odom.header.stamp.sec == 42
    assert odom.child_frame_id == 'base_link'
    assert odom.pose.pose.position.x == 3.0
    assert odom.twist.twist.linear.x == pytest.approx(0.0, abs=1e-12)
    assert odom.twist.twist.linear.y == pytest.approx(-1.0)
    assert odom.twist.twist.angular.z == pytest.approx(0.4)
    assert source.twist.twist.linear.x == 1.0
