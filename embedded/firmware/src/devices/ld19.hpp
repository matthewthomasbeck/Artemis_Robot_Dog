#pragma once

#include "devices/status.hpp"

// LD19 on UART0, receive only, 230400 baud, PWM pin tied to ground.
// One checked 47-byte packet is one LDP line. The revolution is assembled on the Pi.

namespace ld19 {

constexpr int raw_bytes = 47;

struct Packet {
    uint8_t raw[raw_bytes]{};
    bool valid = false;
};

bool init(DevStatus& status);

bool poll(Packet& out);

}  // namespace ld19
