#pragma once

#include "devices/status.hpp"

// TF-Luna on UART1, GP9, 115200, receive only. Frames are 9 bytes at 100 Hz:
// 59 59 dist_l dist_h strength_l strength_h temp_l temp_h checksum.
// The latest sample is copied into SNAP. dist_cm stays -1 until a frame
// has been parsed. There is no separate TFL line.

namespace tfluna {

struct Sample {
    int dist_cm = -1;
    int strength = 0;
    float temp_c = 0;
};

bool init(DevStatus& status);

bool poll(Sample& out);

}  // namespace tfluna
