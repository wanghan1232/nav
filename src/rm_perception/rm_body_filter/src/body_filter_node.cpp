#include <memory>
#include <stdexcept>
#include <string>

#include <pcl/filters/crop_box.h>
#include <pcl_conversions/pcl_conversions.h>

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/point_cloud2.hpp"

class BodyFilterNode : public rclcpp::Node {
public:
  BodyFilterNode() : Node("body_filter") {
    const auto input_topic = declare_parameter<std::string>(
      "input_topic", "/livox/lidar/pointcloud");
    const auto output_topic = declare_parameter<std::string>(
      "output_topic", "/livox/lidar_filtered");
    front_distance_ = declare_parameter<double>("front_distance", 0.2);
    back_distance_ = declare_parameter<double>("back_distance", 0.2);
    left_distance_ = declare_parameter<double>("left_distance", 0.4);
    right_distance_ = declare_parameter<double>("right_distance", 0.2);
    below_distance_ = declare_parameter<double>("below_distance", 0.1);
    above_distance_ = declare_parameter<double>("above_distance", 0.2);

    if (front_distance_ <= 0 || back_distance_ <= 0 ||
        left_distance_ <= 0 || right_distance_ <= 0 ||
        below_distance_ <= 0 || above_distance_ <= 0) {
      throw std::invalid_argument("body filter distances must be positive");
    }

    publisher_ = create_publisher<sensor_msgs::msg::PointCloud2>(
      output_topic, rclcpp::SensorDataQoS());
    subscription_ = create_subscription<sensor_msgs::msg::PointCloud2>(
      input_topic, rclcpp::SensorDataQoS(),
      [this](const sensor_msgs::msg::PointCloud2::SharedPtr msg) {
        pcl::PCLPointCloud2::Ptr input(new pcl::PCLPointCloud2);
        pcl_conversions::toPCL(*msg, *input);
        pcl::CropBox<pcl::PCLPointCloud2> crop;
        crop.setInputCloud(input);
        crop.setMin(Eigen::Vector4f(
          -back_distance_, -right_distance_, -below_distance_, 1.0f));
        crop.setMax(Eigen::Vector4f(
          front_distance_, left_distance_, above_distance_, 1.0f));
        crop.setNegative(true);
        pcl::PCLPointCloud2 filtered;
        crop.filter(filtered);
        sensor_msgs::msg::PointCloud2 output;
        pcl_conversions::fromPCL(filtered, output);
        output.header = msg->header;
        publisher_->publish(std::move(output));
      });
  }

private:
  float front_distance_, back_distance_, left_distance_, right_distance_;
  float below_distance_, above_distance_;
  rclcpp::Subscription<sensor_msgs::msg::PointCloud2>::SharedPtr subscription_;
  rclcpp::Publisher<sensor_msgs::msg::PointCloud2>::SharedPtr publisher_;
};

int main(int argc, char ** argv) {
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<BodyFilterNode>());
  rclcpp::shutdown();
  return 0;
}
