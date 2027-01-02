#include "artemis_control/robot_state.hpp"

#include <cmath>

namespace artemis_control
{

int jointIndex(const std::string & name)
{
  for (int i = 0; i < kJointCount; ++i) {
    if (name == kJointNames[static_cast<size_t>(i)]) {
      return i;
    }
  }
  return -1;
}

double ageS(Clock::time_point stamp, bool have)
{
  if (!have) {
    return -1.0;
  }
  return std::chrono::duration<double>(Clock::now() - stamp).count();
}

void RobotState::onImu(const sensor_msgs::msg::Imu & msg)
{
  std::lock_guard<std::mutex> lock(mutex_);
  live_.lin_acc[0] = static_cast<float>(msg.linear_acceleration.x);
  live_.lin_acc[1] = static_cast<float>(msg.linear_acceleration.y);
  live_.lin_acc[2] = static_cast<float>(msg.linear_acceleration.z);
  live_.ang_vel[0] = static_cast<float>(msg.angular_velocity.x);
  live_.ang_vel[1] = static_cast<float>(msg.angular_velocity.y);
  live_.ang_vel[2] = static_cast<float>(msg.angular_velocity.z);
  live_.have_imu = true;
  live_.imu_time = Clock::now();
}

void RobotState::onFeet(const std_msgs::msg::Float64MultiArray & msg)
{
  std::lock_guard<std::mutex> lock(mutex_);
  for (int i = 0; i < kFootCount; ++i) {
    if (static_cast<size_t>(i) < msg.data.size()) {
      live_.feet[i] = static_cast<float>(msg.data[static_cast<size_t>(i)]);
    }
  }
  live_.have_feet = msg.data.size() >= static_cast<size_t>(kFootCount);
  live_.feet_time = Clock::now();
}

void RobotState::onRange(const sensor_msgs::msg::Range & msg)
{
  std::lock_guard<std::mutex> lock(mutex_);
  live_.range_m = msg.range;
  live_.have_range = std::isfinite(msg.range);
  live_.range_time = Clock::now();
}

void RobotState::onScan(const sensor_msgs::msg::LaserScan &)
{
  std::lock_guard<std::mutex> lock(mutex_);
  live_.have_scan = true;
  live_.scan_time = Clock::now();
}

void RobotState::onJointStates(const sensor_msgs::msg::JointState & msg)
{
  std::lock_guard<std::mutex> lock(mutex_);
  const bool named = !msg.name.empty();
  int seen = 0;
  for (int i = 0; i < kJointCount; ++i) {
    size_t src = static_cast<size_t>(i);
    if (named) {
      int found = -1;
      for (size_t j = 0; j < msg.name.size(); ++j) {
        if (jointIndex(msg.name[j]) == i) {
          found = static_cast<int>(j);
          break;
        }
      }
      if (found < 0) {
        continue;
      }
      src = static_cast<size_t>(found);
    } else if (msg.position.size() != static_cast<size_t>(kJointCount)) {
      break;
    }
    if (src < msg.position.size()) {
      live_.joint_pos[i] = static_cast<float>(msg.position[src]);
    }
    if (src < msg.velocity.size()) {
      live_.joint_vel[i] = static_cast<float>(msg.velocity[src]);
    }
    seen += 1;
  }
  live_.joints_seen = seen;
  live_.have_joints = seen > 0;
  live_.joints_time = Clock::now();
}

void RobotState::onDepth(const sensor_msgs::msg::Image &)
{
  std::lock_guard<std::mutex> lock(mutex_);
  live_.have_depth = true;
  live_.depth_time = Clock::now();
}

void RobotState::onThermal(const sensor_msgs::msg::Image &)
{
  std::lock_guard<std::mutex> lock(mutex_);
  live_.have_thermal = true;
  live_.thermal_time = Clock::now();
}

void RobotState::onNcs2Output(const std_msgs::msg::Float32MultiArray & msg)
{
  std::lock_guard<std::mutex> lock(mutex_);
  live_.ncs2_n = 0;
  for (int i = 0; i < kJointCount; ++i) {
    if (static_cast<size_t>(i) < msg.data.size()) {
      live_.ncs2[i] = msg.data[static_cast<size_t>(i)];
      live_.ncs2_n += 1;
    }
  }
  live_.have_ncs2 = live_.ncs2_n == kJointCount;
  live_.ncs2_time = Clock::now();
}

void RobotState::snapshot()
{
  std::lock_guard<std::mutex> lock(mutex_);
  held_ = live_;
}

const Sample & RobotState::sample() const
{
  return held_;
}

}  // namespace artemis_control
