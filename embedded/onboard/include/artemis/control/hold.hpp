#pragma once

#include <vector>

// Calibration pose from the contract: each joint at default_joint_pos_rad.
// This is the command until a policy file is loaded.

namespace artemis::control {

class Hold {
 public:
    bool targets(std::vector<double>& joint_pos_rad) const;
};

}  // namespace artemis::control
