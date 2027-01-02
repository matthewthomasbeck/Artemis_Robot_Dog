#pragma once

#include "artemis_control/fsm.hpp"
#include "artemis_control/robot_state.hpp"

namespace artemis_control
{

// Stale sensors, missing motors, hot Pi. May force Fault.
class Health
{
public:
  void setHardwareTesting(bool on);
  void check(const RobotState & state, Fsm & fsm);

private:
  bool hardware_testing_ = true;
};

}  // namespace artemis_control
