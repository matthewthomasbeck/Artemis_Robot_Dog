#pragma once

#include "artemis/observation.hpp"

#include <string>
#include <vector>

// OpenVINO 2022.3 on the NCS2, device MYRIAD. The model stays in this process.
// load() reads simulation/policy: the IR, IO_descriptors.yaml, and env.yaml.
// infer() reads the packed observation and writes twelve absolute joint targets.
// There is no extra ROS topic for the gait result.

namespace artemis::control {

class Policy {
 public:
    bool load(const std::string& policy_dir);

    bool infer(const Observation& observation, std::vector<double>& joint_pos_rad);
};

}  // namespace artemis::control
