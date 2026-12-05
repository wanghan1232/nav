#include <cmath>
#include <memory>
#include <string>

#include "livox_ros_driver2/msg/custom_msg.hpp"
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/point_cloud2.hpp"
#include "sensor_msgs/msg/point_field.hpp"
#include "sensor_msgs/point_cloud2_iterator.hpp"

class CustomToPointCloud2Node : public rclcpp::Node {
public:
  CustomToPointCloud2Node() : Node("custom_to_pointcloud2") {
    const auto input_topic = declare_parameter<std::string>("input_topic", "/livox/lidar");
    const auto output_topic = declare_parameter<std::string>(
      "output_topic", "/livox/lidar/pointcloud");
    publisher_ = create_publisher<sensor_msgs::msg::PointCloud2>(
      output_topic, rclcpp::SensorDataQoS());
    subscription_ = create_subscription<livox_ros_driver2::msg::CustomMsg>(
      input_topic, rclcpp::SensorDataQoS(),
      [this](const livox_ros_driver2::msg::CustomMsg::SharedPtr msg) {
        sensor_msgs::msg::PointCloud2 cloud;
        cloud.header = msg->header;
        sensor_msgs::PointCloud2Modifier modifier(cloud);
        modifier.setPointCloud2Fields(
          4,
          "x", 1, sensor_msgs::msg::PointField::FLOAT32,
          "y", 1, sensor_msgs::msg::PointField::FLOAT32,
          "z", 1, sensor_msgs::msg::PointField::FLOAT32,
          "intensity", 1, sensor_msgs::msg::PointField::FLOAT32);

        std::size_t valid_count = 0;
        for (const auto & point : msg->points) {
          const auto tag = point.tag & 0x30;
          if ((tag == 0x00 || tag == 0x10) &&
              std::isfinite(point.x) && std::isfinite(point.y) &&
              std::isfinite(point.z)) {
            ++valid_count;
          }
        }
        modifier.resize(valid_count);
        sensor_msgs::PointCloud2Iterator<float> x(cloud, "x");
        sensor_msgs::PointCloud2Iterator<float> y(cloud, "y");
        sensor_msgs::PointCloud2Iterator<float> z(cloud, "z");
        sensor_msgs::PointCloud2Iterator<float> intensity(cloud, "intensity");
        for (const auto & point : msg->points) {
          const auto tag = point.tag & 0x30;
          if ((tag != 0x00 && tag != 0x10) ||
              !std::isfinite(point.x) || !std::isfinite(point.y) ||
              !std::isfinite(point.z)) {
            continue;
          }
          *x = point.x;
          *y = point.y;
          *z = point.z;
          *intensity = static_cast<float>(point.reflectivity);
          ++x;
          ++y;
          ++z;
          ++intensity;
        }
        publisher_->publish(std::move(cloud));
      });
  }

private:
  rclcpp::Subscription<livox_ros_driver2::msg::CustomMsg>::SharedPtr subscription_;
  rclcpp::Publisher<sensor_msgs::msg::PointCloud2>::SharedPtr publisher_;
};

int main(int argc, char ** argv) {
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<CustomToPointCloud2Node>());
  rclcpp::shutdown();
  return 0;
}
