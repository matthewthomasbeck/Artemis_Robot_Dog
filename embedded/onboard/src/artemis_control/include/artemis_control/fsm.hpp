#pragma once

#include "artemis_control/command.hpp"
#include "artemis_control/robot_state.hpp"

namespace artemis_control
{

enum class Mode
{
  Idle,
  Stand,
  Walk,
  Stair,
  Stop,
  Fault,
};

// Modes sit above the gait policy. hardware_testing stays in Idle.
class Fsm
{
public:
  void setHardwareTesting(bool on);
  void tick(const RobotState & state, const Command & command);
  Mode mode() const;
  void enterIdle();
  void enterStand();
  void enterWalk();
  void enterStair();
  void enterStop();
  void enterFault();

private:
  Mode mode_ = Mode::Idle;
  bool hardware_testing_ = true;
};

}  // namespace artemis_control
