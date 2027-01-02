#include "artemis_control/fsm.hpp"

namespace artemis_control
{

void Fsm::tick(const RobotState &, const Command &)
{
}

Mode Fsm::mode() const
{
  return mode_;
}

void Fsm::enterIdle()
{
}

void Fsm::enterStand()
{
}

void Fsm::enterWalk()
{
}

void Fsm::enterStair()
{
}

void Fsm::enterStop()
{
}

void Fsm::enterFault()
{
}

}  // namespace artemis_control
