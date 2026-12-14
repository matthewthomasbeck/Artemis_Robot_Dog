#pragma once

#include <cstdint>
#include <vector>

// Packed order matches simulation/policy/IO_descriptors.yaml.
// joint_pos (12, rad), joint_vel (12, rad/s), base_lin_acc (3, m/s^2),
// base_ang_vel (3, rad/s), foot_voltage (4, V). Scales are 1.
// Position is absolute radians on the 14-bit encoder grid, not an offset from a crouch.
// Specific force arrives from the Pico in g. Multiply by the contract gravity.
// Gyro arrives in °/s. The fixed joint imu_joint rotates both into base_link.

namespace artemis {

struct Observation {
    std::vector<double> joint_pos_rad;
    std::vector<double> joint_vel_rad_s;
    double base_lin_acc_m_s2[3] = {};
    double base_ang_vel_rad_s[3] = {};
    double foot_voltage[4] = {};
    std::vector<double> values;
    int joint_state_age_ms = -1;
    int imu_age_ms = -1;
    int feet_age_ms = -1;
};

double quantize_position(double radians, int encoder_bits);

void specific_force(double ax_g, double ay_g, double az_g, double gravity_m_s2, const double rpy[3],
                    double out_m_s2[3]);

void gyro_rad_s(double gx_dps, double gy_dps, double gz_dps, const double rpy[3], double out_rad_s[3]);

void pack(Observation& observation);

}  // namespace artemis
