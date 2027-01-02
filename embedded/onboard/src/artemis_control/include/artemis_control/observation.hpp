#pragma once

#include <array>

#include "artemis_control/robot_state.hpp"

namespace artemis_control
{

// Packs the contract observation from the latest robot state.
class Observation
{
public:
  void pack(const RobotState & state);
  const std::array<float, kObservationSize> & data() const;

private:
  std::array<float, kObservationSize> data_{};
};

}  // namespace artemis_control
