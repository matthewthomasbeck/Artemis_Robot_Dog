#include "artemis_control/gait.hpp"

namespace artemis_control
{

void Gait::setHardwareTesting(bool on)
{
  hardware_testing_ = on;
}

void Gait::tick(
  const RobotState & state, const Command &, Mode mode, Observation & observation)
{
  observation.pack(state);
  publish_observation_ = true;
  publish_ncs2_ = false;
  publish_joints_ = false;

  if (hardware_testing_ || mode == Mode::Idle || mode == Mode::Fault) {
    return;
  }

  const Sample & sample = state.sample();
  if (mode == Mode::Stand || mode == Mode::Stop) {
    for (int i = 0; i < kJointCount; ++i) {
      targets_[static_cast<size_t>(i)] = (mode == Mode::Stop && sample.have_joints) ?
        sample.joint_pos[i] : 0.0f;
    }
    publish_joints_ = true;
    return;
  }

  if (mode == Mode::Walk || mode == Mode::Stair) {
    publish_ncs2_ = true;
    if (!sample.have_ncs2) {
      return;
    }
    for (int i = 0; i < kJointCount; ++i) {
      targets_[static_cast<size_t>(i)] = sample.ncs2[i];
    }
    publish_joints_ = true;
  }
}

bool Gait::publishObservation() const
{
  return publish_observation_;
}

bool Gait::publishNcs2() const
{
  return publish_ncs2_;
}

bool Gait::publishJoints() const
{
  return publish_joints_;
}

const std::array<float, kJointCount> & Gait::jointTargets() const
{
  return targets_;
}

}  // namespace artemis_control
