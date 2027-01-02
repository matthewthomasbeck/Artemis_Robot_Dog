#include "artemis_control/command.hpp"

namespace artemis_control
{

void CommandQueue::onCommand(const Command &)
{
}

Command CommandQueue::latest() const
{
  return {};
}

}  // namespace artemis_control
