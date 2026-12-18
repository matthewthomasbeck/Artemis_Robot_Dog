#include "artemis_edulite_driver/edulite.hpp"

#include <cmath>
#include <cstring>

namespace artemis_edulite_driver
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

bool parseCommand(
  const std::vector<std::string> & names, const std::vector<double> & positions,
  std::vector<JointTarget> & targets, std::string & error)
{
  targets.clear();
  error.clear();
  if (names.empty()) {
    if (positions.empty()) {
      return true;
    }
    if (static_cast<int>(positions.size()) != kJointCount) {
      error = "a joint command with no names needs 12 positions in contracted order";
      return false;
    }
    for (int i = 0; i < kJointCount; ++i) {
      if (!std::isfinite(positions[static_cast<size_t>(i)])) {
        error = std::string(kJointNames[static_cast<size_t>(i)]) + " position is not finite";
        continue;
      }
      targets.push_back(JointTarget{i, positions[static_cast<size_t>(i)]});
    }
    return true;
  }
  if (names.size() != positions.size()) {
    error = "joint command names and positions differ in length";
    return false;
  }
  for (size_t i = 0; i < names.size(); ++i) {
    const int index = jointIndex(names[i]);
    if (index < 0) {
      error = "unknown joint " + names[i];
      continue;
    }
    if (!std::isfinite(positions[i])) {
      error = names[i] + " position is not finite";
      continue;
    }
    targets.push_back(JointTarget{index, positions[i]});
  }
  return true;
}

namespace
{

constexpr double kPi = 3.14159265358979323846;

uint32_t requestId(uint8_t msg_type, uint8_t host_id, uint8_t motor_id)
{
  return uint32_t{motor_id} | (uint32_t{host_id} << 8) | (uint32_t{msg_type} << 24);
}

void writeParamFloat(CanFrame & out, uint8_t host_id, uint8_t motor_id, uint16_t param, float value)
{
  out = CanFrame{};
  out.id = requestId(kMsgWriteParam, host_id, motor_id);
  out.len = 8;
  out.extended = true;
  out.data[0] = static_cast<uint8_t>(param & 0xFF);
  out.data[1] = static_cast<uint8_t>(param >> 8);
  uint32_t bits = 0;
  std::memcpy(&bits, &value, sizeof(bits));
  out.data[4] = static_cast<uint8_t>(bits & 0xFF);
  out.data[5] = static_cast<uint8_t>((bits >> 8) & 0xFF);
  out.data[6] = static_cast<uint8_t>((bits >> 16) & 0xFF);
  out.data[7] = static_cast<uint8_t>((bits >> 24) & 0xFF);
}

uint16_t readBe16(const uint8_t * bytes)
{
  return static_cast<uint16_t>((uint16_t{bytes[0]} << 8) | bytes[1]);
}

double unscale(uint16_t raw, double full_scale)
{
  return (static_cast<double>(raw) / 65535.0 * full_scale) - full_scale / 2.0;
}

}  // namespace

bool encodeRunModePosition(uint8_t host_id, uint8_t motor_id, CanFrame & out)
{
  out = CanFrame{};
  out.id = requestId(kMsgWriteParam, host_id, motor_id);
  out.len = 8;
  out.extended = true;
  out.data[0] = static_cast<uint8_t>(kParamRunMode & 0xFF);
  out.data[1] = static_cast<uint8_t>(kParamRunMode >> 8);
  out.data[4] = kRunModePosition;
  return true;
}

bool encodeEnable(uint8_t host_id, uint8_t motor_id, CanFrame & out)
{
  out = CanFrame{};
  out.id = requestId(kMsgEnable, host_id, motor_id);
  out.len = 8;
  out.extended = true;
  return true;
}

bool encodeLocRef(uint8_t host_id, uint8_t motor_id, double position_rad, CanFrame & out)
{
  if (!std::isfinite(position_rad)) {
    return false;
  }
  writeParamFloat(out, host_id, motor_id, kParamLocRef, static_cast<float>(position_rad));
  return true;
}

bool decodeFeedback(const CanFrame & in, uint8_t host_id, Feedback & out)
{
  if (!in.extended || in.error || in.remote || in.len < 8) {
    return false;
  }
  const uint8_t msg = static_cast<uint8_t>((in.id >> 24) & 0x1F);
  const uint8_t motor_id = static_cast<uint8_t>((in.id >> 8) & 0xFF);
  const uint8_t host = static_cast<uint8_t>(in.id & 0xFF);
  if (msg != kMsgFeedback || host != host_id) {
    return false;
  }
  Feedback feedback;
  feedback.motor_id = motor_id;
  feedback.faults = static_cast<uint8_t>((in.id >> 16) & 0x1F);
  feedback.mode = static_cast<uint8_t>((in.id & 0x400000u) >> 22);
  const uint16_t angle = readBe16(in.data);
  feedback.position_rad = (static_cast<double>(angle) / 65535.0 * 8.0 * kPi) - 4.0 * kPi;
  feedback.velocity_rad_s = unscale(readBe16(in.data + 2), kVelocityFullScale);
  feedback.torque_nm = unscale(readBe16(in.data + 4), kTorqueFullScale);
  feedback.temp_c = static_cast<double>(readBe16(in.data + 6)) / 10.0;
  out = feedback;
  return true;
}

}  // namespace artemis_edulite_driver
