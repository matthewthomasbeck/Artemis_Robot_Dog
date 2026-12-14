#pragma once

#include "devices/status.hpp"

#include <cstddef>

// Lines the Pi sends. main.cpp handles Ping, Status, StreamOn, and StreamOff.
// Init, Scan, and Read are the bench commands. They are not wired yet.

namespace protocol {

enum class Command {
    Ping,
    Status,
    Init,
    Scan,
    Read,
    StreamOn,
    StreamOff,
    Unknown,
};

Command parse_command(const char* line);

void format_status(const DevStatus* devices, int count, char* out, size_t out_len);

}  // namespace protocol
