#include "artemis_control/observation.hpp"

namespace artemis_control
{

void Observation::pack(const RobotState & state)
{
  const Sample & in = state.sample();
  int n = 0;
  for (int i = 0; i < kJointCount; ++i) {
    data_[static_cast<size_t>(n++)] = in.joint_pos[i];
  }
  for (int i = 0; i < kJointCount; ++i) {
    data_[static_cast<size_t>(n++)] = in.joint_vel[i];
  }
  for (int i = 0; i < 3; ++i) {
    data_[static_cast<size_t>(n++)] = in.lin_acc[i];
  }
  for (int i = 0; i < 3; ++i) {
    data_[static_cast<size_t>(n++)] = in.ang_vel[i];
  }
  for (int i = 0; i < kFootCount; ++i) {
    data_[static_cast<size_t>(n++)] = in.feet[i];
  }
}

const std::array<float, kObservationSize> & Observation::data() const
{
  return data_;
}

}  // namespace artemis_control
