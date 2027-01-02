#pragma once

#include "artemis_control/fsm.hpp"
#include "artemis_control/robot_state.hpp"

namespace artemis_control
{

// Stale sensors, missing motors, hot Pi, lost gateway. May force Fault.
class Health
{
public:
  void check(const RobotState & state, Fsm & fsm);
};

}  // namespace artemis_control
