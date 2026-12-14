#pragma once

#include <cstdint>
#include <string>

// Same fields as firmware/src/protocol/snap.hpp and contract.yaml firmware.snap.
// The Pi sends PING and STREAM, then only reads. It does not sample the chips.

namespace artemis::pico {

struct Snap {
    uint32_t ms = 0;
    uint32_t seq = 0;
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

struct Ld19Line {
    uint32_t ms = 0;
    uint8_t raw[47]{};
};

enum class LineKind {
    Snap,
    Ldp,
    Pong,
    Status,
    Ignore,
    Bad,
};

struct Parsed {
    LineKind kind = LineKind::Bad;
    Snap snap;
    Ld19Line ldp;
    std::string text;
};

Parsed parse_line(const std::string& line);

}  // namespace artemis::pico
