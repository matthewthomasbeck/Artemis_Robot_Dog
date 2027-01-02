#pragma once

#include "artemis_control/command.hpp"
#include "artemis_control/fsm.hpp"
#include "artemis_control/observation.hpp"
#include "artemis_control/robot_state.hpp"

namespace artemis_control
{

// Walk and stair: observation to NCS2, NCS2 output to joint targets.
// hardware_testing leaves this empty and does not command motors.
class Gait
{
public:
  void tick(
    const RobotState & state, const Command & command, Mode mode, Observation & observation);
};

}  // namespace artemis_control
