#pragma once

#include <array>
#include <chrono>
#include <mutex>
#include <string>

#include <sensor_msgs/msg/image.hpp>
#include <sensor_msgs/msg/imu.hpp>
#include <sensor_msgs/msg/joint_state.hpp>
#include <sensor_msgs/msg/laser_scan.hpp>
#include <sensor_msgs/msg/range.hpp>
#include <std_msgs/msg/float32_multi_array.hpp>
#include <std_msgs/msg/float64_multi_array.hpp>

namespace artemis_control
{

inline constexpr int kJointCount = 12;
inline constexpr int kFootCount = 4;
inline constexpr int kObservationSize = 34;

inline constexpr std::array<const char *, kJointCount> kJointNames = {
  "FL_hip_joint", "FL_thigh_joint", "FL_calf_joint",
  "FR_hip_joint", "FR_thigh_joint", "FR_calf_joint",
  "RL_hip_joint", "RL_thigh_joint", "RL_calf_joint",
  "RR_hip_joint", "RR_thigh_joint", "RR_calf_joint",
};

using Clock = std::chrono::steady_clock;

// One held copy of the latest driver samples.
struct Sample
{
  float joint_pos[kJointCount] = {};
  float joint_vel[kJointCount] = {};
  float lin_acc[3] = {};
  float ang_vel[3] = {};
  float feet[kFootCount] = {};
  float range_m = 0;
  float ncs2[kJointCount] = {};
  int ncs2_n = 0;
  int joints_seen = 0;
  bool have_imu = false;
  bool have_feet = false;
  bool have_range = false;
  bool have_scan = false;
  bool have_joints = false;
  bool have_depth = false;
  bool have_thermal = false;
  bool have_ncs2 = false;
  Clock::time_point imu_time{};
  Clock::time_point feet_time{};
  Clock::time_point range_time{};
  Clock::time_point scan_time{};
  Clock::time_point joints_time{};
  Clock::time_point depth_time{};
  Clock::time_point thermal_time{};
  Clock::time_point ncs2_time{};
};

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

  const Sample & sample() const;

private:
  std::mutex mutex_;
  Sample live_;
  Sample held_;
};

int jointIndex(const std::string & name);
double ageS(Clock::time_point stamp, bool have);

}  // namespace artemis_control
