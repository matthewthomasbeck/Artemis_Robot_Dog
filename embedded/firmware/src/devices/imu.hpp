#pragma once

#include "devices/status.hpp"

// MPU6050 on I2C0, address 0x68, AD0 tied to ground.
// Full scale is ±8 g and ±1000 °/s, the ranges in the contract.
// SNAP carries specific force in g and angular rate in °/s.

namespace imu {

struct Sample {
    float ax_g = 0;
    float ay_g = 0;
    float az_g = 0;
    float gx_dps = 0;
    float gy_dps = 0;
    float gz_dps = 0;
    float temp_c = 0;
};

bool init(DevStatus& status);

bool read(Sample& out);

}  // namespace imu
