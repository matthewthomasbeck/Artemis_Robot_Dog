#pragma once

#include "artemis_control/robot_state.hpp"

namespace artemis_control
{

// Packs the contract observation from the latest robot state.
class Observation
{
public:
  void pack(const RobotState & state);
};

}  // namespace artemis_control
