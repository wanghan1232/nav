cmake_minimum_required(VERSION 3.8)
project(livox_custom_to_pointcloud2)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(livox_ros_driver2 REQUIRED)

add_executable(custom_to_pointcloud2_node src/custom_to_pointcloud2_node.cpp)
ament_target_dependencies(custom_to_pointcloud2_node
  rclcpp sensor_msgs livox_ros_driver2)

install(TARGETS custom_to_pointcloud2_node DESTINATION lib/${PROJECT_NAME})
ament_package()
