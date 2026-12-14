#pragma once

#include <cstdint>

// One record per chip. main prints these on STATUS.
// Names the Pi matches: imu, ads1115, tfluna, ld19.

enum class DevState : uint8_t {
    NotStarted,
    Ok,
    NotFound,
    Error,
};

struct DevStatus {
    const char* name = "?";
    DevState state = DevState::NotStarted;
    uint8_t addr = 0;
    char detail[64]{};
};

inline const char* dev_state_str(DevState) { return ""; }

inline void dev_reset(DevStatus&, const char*) {}
