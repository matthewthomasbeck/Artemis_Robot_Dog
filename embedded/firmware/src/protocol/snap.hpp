#pragma once

#include <cstddef>
#include <cstdint>

// One line per round, at snap_period_ms (10 ms, 100 Hz).
// SNAP <ms> <seq> <ax_g> <ay_g> <az_g> <gx_dps> <gy_dps> <gz_dps> <temp_c>
//      <v0> <v1> <v2> <v3> <mask> <dist_cm> <strength> <tfl_temp_c>
// LDP <ms> <94 hex chars> is a separate line. The lidar is a stream.

namespace protocol {

struct Snap {
    float ax_g = 0;
    float ay_g = 0;
    float az_g = 0;
    float gx_dps = 0;
    float gy_dps = 0;
    float gz_dps = 0;
    float temp_c = 0;
    float volts[4] = {};
    int mask = 0;
    int dist_cm = -1;
    int strength = 0;
    float tfl_temp_c = 0;
};

void format_snap(const Snap& snap, uint32_t ms, uint32_t seq, char* out, size_t out_len);

void format_ldp(uint32_t ms, const uint8_t* raw, size_t raw_len, char* out, size_t out_len);

}  // namespace protocol
