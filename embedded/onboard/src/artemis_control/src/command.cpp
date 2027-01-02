#include "artemis_control/command.hpp"

namespace artemis_control
{

void CommandQueue::onCommand(const Command & command)
{
  std::lock_guard<std::mutex> lock(mutex_);
  latest_ = command;
}

Command CommandQueue::latest() const
{
  std::lock_guard<std::mutex> lock(mutex_);
  return latest_;
}

}  // namespace artemis_control
