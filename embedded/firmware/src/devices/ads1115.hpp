#pragma once

#include "devices/status.hpp"

// ADS1115 on I2C0. ADDR is tied to GND (0x48). The same strap on the Pi has
// also answered as 0x4B, which is ADDR read as SCL. init and read hunt
// 0x48, 0x4B, 0x49, and 0x4A, last address first.
//
// Single-shot, ±4.096 V, 128 SPS shared by the four channels.
// read() does not wait out the 8 ms conversion. It returns false until a
// channel finishes, then true with that channel's bit set in mask.
// volts[0] is AIN0. Solder order is FL, FR, RL, RR.
// A miss keeps the previous volts. The caller repeats those on the next SNAP.
// main drains this on every pass, not on the SNAP tick, so the SNAP clock
// does not hold each foot below 32 Hz.

namespace ads1115 {

constexpr int channel_count = 4;

struct Sample {
    float volts[channel_count] = {};
    int mask = 0;
};

bool init(DevStatus& status);

bool read(Sample& out);

}  // namespace ads1115
