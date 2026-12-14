#pragma once

#include <cstddef>
#include <cstdint>

// CAN 2.0 extended frames, 1 Mbit/s, interface can0.
// Ids follow joint order and start at 1. FL_hip_joint is 1, RR_calf_joint is 12.
// The payload bytes are contract actuator.can_codec: unwritten.
// The Pi sends position in radians. It does not send a torque.

namespace artemis::actuators {

struct JointSample {
    int can_id = 0;
    double position_rad = 0;
    double velocity_rad_s = 0;
    double effort_nm = 0;
};

int can_id_for_index(int joint_index);

bool encode_position(int can_id, double position_rad, uint8_t* frame, size_t& len);

bool decode_status(int can_id, const uint8_t* frame, size_t len, JointSample& out);

}  // namespace artemis::actuators
