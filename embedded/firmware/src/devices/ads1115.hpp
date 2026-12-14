#pragma once

#include "devices/status.hpp"

// ADS1115 on I2C0, address 0x48, ADDR tied to ground.
// Single-shot, ±4.096 V, 128 SPS shared by the four channels.
// volts[0] is AIN0. mask bit 0 is set when that channel converted
// since the previous SNAP. Solder order is FL, FR, RL, RR.

namespace ads1115 {

struct Sample {
    float volts[4] = {};
    int mask = 0;
};

bool init(DevStatus& status);

bool read(Sample& out);

}  // namespace ads1115
