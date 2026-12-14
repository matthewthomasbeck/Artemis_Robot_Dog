#pragma once

#include <string>
#include <vector>

// mechanical/description/contract.yaml is the only name table.
// load() is the reader. Joint names and topic strings are not copied here.
//
// Topics: joint_states, joint_command, imu, feet, range, scan,
// thermal_image, thermal_info, depth_image, depth_info, camera_image, camera_info.
// Joint order: FL, FR, RL, RR, and within a leg hip, thigh, calf.
// CAN ids follow that order, starting at 1. FL_hip_joint is 1.

namespace artemis::contract {

bool load(const std::string& path);

const std::string& topic(const std::string& key);

const std::vector<std::string>& joint_names();

int control_hz();

int joint_state_hz();

int observation_size();

double gravity_m_s2();

const std::string& firmware_version();

}  // namespace artemis::contract
