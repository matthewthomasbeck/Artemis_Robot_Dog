#pragma once

#include <sensor_msgs/msg/image.hpp>
#include <sensor_msgs/msg/imu.hpp>
#include <sensor_msgs/msg/joint_state.hpp>
#include <sensor_msgs/msg/laser_scan.hpp>
#include <sensor_msgs/msg/range.hpp>
#include <std_msgs/msg/float32_multi_array.hpp>
#include <std_msgs/msg/float64_multi_array.hpp>

namespace artemis_control
{

// Latest samples from the driver topics. Callbacks write; the 50 Hz tick reads.
class RobotState
{
public:
  void onImu(const sensor_msgs::msg::Imu & msg);
  void onFeet(const std_msgs::msg::Float64MultiArray & msg);
  void onRange(const sensor_msgs::msg::Range & msg);
  void onScan(const sensor_msgs::msg::LaserScan & msg);
  void onJointStates(const sensor_msgs::msg::JointState & msg);
  void onDepth(const sensor_msgs::msg::Image & msg);
  void onThermal(const sensor_msgs::msg::Image & msg);
  void onNcs2Output(const std_msgs::msg::Float32MultiArray & msg);
  void snapshot();
};

}  // namespace artemis_control
