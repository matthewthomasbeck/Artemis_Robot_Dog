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

// The EduLite 05 frame layout is not written yet. contract.yaml has
// can_codec: unwritten, and electrical/components/edulite05/manual.pdf is the
// source for that layout. Both functions refuse the conversion and leave their
// outputs unchanged, so a caller cannot put a guessed frame on the bus.
bool encodePosition(int joint_index, double position_rad, CanFrame & out);
bool decodeStatus(const CanFrame & in, int & joint_index, double & position_rad);

}  // namespace artemis_edulite_driver
