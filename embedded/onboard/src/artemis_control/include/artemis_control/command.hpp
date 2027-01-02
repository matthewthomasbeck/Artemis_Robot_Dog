#pragma once

#include <mutex>
#include <string>

namespace artemis_control
{

// Operator command. A mode and a velocity, not a joint target.
struct Command
{
  std::string mode;
  float vx = 0;
  float vy = 0;
  float yaw_rate = 0;
};

class CommandQueue
{
public:
  void onCommand(const Command & command);
  Command latest() const;

private:
  mutable std::mutex mutex_;
  Command latest_;
};

}  // namespace artemis_control
