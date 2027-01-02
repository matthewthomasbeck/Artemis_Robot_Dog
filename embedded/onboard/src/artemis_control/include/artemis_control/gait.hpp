#pragma once

#include <array>

#include "artemis_control/command.hpp"
#include "artemis_control/fsm.hpp"
#include "artemis_control/observation.hpp"
#include "artemis_control/robot_state.hpp"

namespace artemis_control
{

// Walk and stair: observation to NCS2, NCS2 output to joint targets.
// hardware_testing packs the observation and does not command motors.
class Gait
{
public:
  void setHardwareTesting(bool on);
  void tick(
    const RobotState & state, const Command & command, Mode mode, Observation & observation);

  bool publishObservation() const;
  bool publishNcs2() const;
  bool publishJoints() const;
  const std::array<float, kJointCount> & jointTargets() const;

private:
  bool hardware_testing_ = true;
  bool publish_observation_ = false;
  bool publish_ncs2_ = false;
  bool publish_joints_ = false;
  std::array<float, kJointCount> targets_{};
};

}  // namespace artemis_control
