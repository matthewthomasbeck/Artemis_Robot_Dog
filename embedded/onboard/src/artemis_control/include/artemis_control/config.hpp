#pragma once

#include <string>

namespace artemis_control
{

// Robot-level values from embedded/onboard/config/artemis.yaml.
struct RobotConfig
{
  unsigned pico_rate_hz = 100;
  bool pico_stream = true;
  unsigned rate_hz = 50;
  std::string mode = "hardware_testing";
};

// Reads pico.rate_hz, pico.stream, raspberrypi.rate_hz, and raspberrypi.mode.
// Throws std::runtime_error when the file is missing or a value is out of range.
RobotConfig loadRobotConfig(const std::string & path);

}  // namespace artemis_control
