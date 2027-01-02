#include "artemis_control/fsm.hpp"

namespace artemis_control
{

void Fsm::setHardwareTesting(bool on)
{
  hardware_testing_ = on;
  if (hardware_testing_) {
    enterIdle();
  }
}

void Fsm::tick(const RobotState &, const Command & command)
{
  if (hardware_testing_) {
    enterIdle();
    return;
  }
  if (mode_ == Mode::Fault) {
    if (command.mode == "idle") {
      enterIdle();
    } else if (command.mode == "stop") {
      enterStop();
    }
    return;
  }
  if (command.mode.empty()) {
    return;
  }
  if (command.mode == "idle") {
    enterIdle();
  } else if (command.mode == "stand") {
    enterStand();
  } else if (command.mode == "walk") {
    enterWalk();
  } else if (command.mode == "stair") {
    enterStair();
  } else if (command.mode == "stop") {
    enterStop();
  } else if (command.mode == "fault") {
    enterFault();
  }
}

Mode Fsm::mode() const
{
  return mode_;
}

void Fsm::enterIdle()
{
  mode_ = Mode::Idle;
}

void Fsm::enterStand()
{
  mode_ = Mode::Stand;
}

void Fsm::enterWalk()
{
  mode_ = Mode::Walk;
}

void Fsm::enterStair()
{
  mode_ = Mode::Stair;
}

void Fsm::enterStop()
{
  mode_ = Mode::Stop;
}

void Fsm::enterFault()
{
  mode_ = Mode::Fault;
}

}  // namespace artemis_control
