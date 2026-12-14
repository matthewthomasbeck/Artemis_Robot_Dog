#pragma once

#include "artemis/observation.hpp"

#include <vector>

// accept() is the only path from a target vector to /artemis/joint_command.
// A command passes when joint state, imu, and feet are each younger than two
// periods, every contracted joint is present, the packed observation has the
// contracted length, the target vector has one finite radian per joint.
// Angle limits stay open until joints.angle_limit_rad is measured.
// Torque and speed limits stay on the EduLite05 and in Isaac's DC motor.
// This gate does not rewrite a position into a torque.

namespace artemis::safety {

bool fresh(const Observation& observation);

bool accept(const Observation& observation, const std::vector<double>& targets_rad);

}  // namespace artemis::safety
