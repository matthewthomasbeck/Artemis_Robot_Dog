#include "artemis_edulite_driver/edulite.hpp"

#include <cmath>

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

bool encodePosition(int, double, CanFrame &)
{
  // The manual's extended-frame layout is not transcribed yet. Returning false
  // leaves `out` untouched so the socket is not asked to send a placeholder.
  return false;
}

bool decodeStatus(const CanFrame &, int &, double &)
{
  return false;
}

}  // namespace artemis_edulite_driver
