#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace artemis_edulite_driver
{

// FL, FR, RL, RR, and within each leg hip, thigh, calf. These are the URDF names.
// mechanical/description/contract.yaml calls this the contracted order.
inline constexpr int kJointCount = 12;
inline constexpr std::array<const char *, kJointCount> kJointNames = {
  "FL_hip_joint", "FL_thigh_joint", "FL_calf_joint",
  "FR_hip_joint", "FR_thigh_joint", "FR_calf_joint",
  "RL_hip_joint", "RL_thigh_joint", "RL_calf_joint",
  "RR_hip_joint", "RR_thigh_joint", "RR_calf_joint",
};

struct CanFrame
{
  uint32_t id = 0;
  uint8_t len = 0;
  uint8_t data[8] = {};
  bool extended = false;
  bool remote = false;
  bool error = false;
};

struct JointTarget
{
  int index = 0;
  double position_rad = 0;
};

int jointIndex(const std::string & name);

// Names and positions come from sensor_msgs/JointState. An empty name list with
// 12 positions uses the contracted order. Returns false when the message shape
// is unusable; known joints still land in `targets` when it returns true.
bool parseCommand(
  const std::vector<std::string> & names, const std::vector<double> & positions,
  std::vector<JointTarget> & targets, std::string & error);

// Extended-frame layout from the RobStride client that commands these motors.
// A request id is motor_id in the low byte, host_id in the next, and the
// message type in bits 24..28. A feedback id swaps the two addresses.
inline constexpr uint8_t kDefaultHostId = 0xAA;
inline constexpr uint8_t kMsgFeedback = 2;
inline constexpr uint8_t kMsgEnable = 3;
inline constexpr uint8_t kMsgWriteParam = 18;
inline constexpr uint16_t kParamRunMode = 0x7005;
inline constexpr uint16_t kParamLocRef = 0x7016;
inline constexpr uint8_t kRunModePosition = 1;
// Type-1 feedback full scale: angle is ±4π, then these two spans.
inline constexpr double kVelocityFullScale = 88.0;
inline constexpr double kTorqueFullScale = 34.0;

struct Feedback
{
  uint8_t motor_id = 0;
  double position_rad = 0;
  double velocity_rad_s = 0;
  double torque_nm = 0;
  double temp_c = 0;
  uint8_t faults = 0;
  uint8_t mode = 0;
};

// Position loop. Each frame is extended and 8 bytes. A non-finite position
// leaves `out` unchanged and returns false.
bool encodeRunModePosition(uint8_t host_id, uint8_t motor_id, CanFrame & out);
bool encodeEnable(uint8_t host_id, uint8_t motor_id, CanFrame & out);
bool encodeLocRef(uint8_t host_id, uint8_t motor_id, double position_rad, CanFrame & out);

// Type-2 feedback addressed to host_id. Other frames return false and leave `out` unchanged.
bool decodeFeedback(const CanFrame & in, uint8_t host_id, Feedback & out);

}  // namespace artemis_edulite_driver
