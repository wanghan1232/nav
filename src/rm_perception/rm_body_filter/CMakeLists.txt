cmake_minimum_required(VERSION 3.8)
project(rm_body_filter)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(pcl_conversions REQUIRED)
find_package(PCL REQUIRED COMPONENTS filters)

add_executable(body_filter_node src/body_filter_node.cpp)
ament_target_dependencies(body_filter_node rclcpp sensor_msgs pcl_conversions)
target_include_directories(body_filter_node PRIVATE ${PCL_INCLUDE_DIRS})
target_link_libraries(body_filter_node ${PCL_LIBRARIES})

install(TARGETS body_filter_node DESTINATION lib/${PROJECT_NAME})
ament_package()
