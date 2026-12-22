#pragma once

#include "devices/status.hpp"

#include <cstddef>

// Lines the Pi sends. RATE carries the master Hz from onboard.
// Scan and Read are the bench commands. They are not wired yet.

namespace protocol {

constexpr unsigned kRateMinHz = 1;
constexpr unsigned kRateMaxHz = 2000;

enum class Command {
    Ping,
    Status,
    Init,
    Scan,
    Read,
    StreamOn,
    StreamOff,
    RateQuery,
    RateAuto,
    RateSet,
    RateBad,
    Unknown,
};

struct Request {
    Command command = Command::Unknown;
    unsigned rate_hz = 0;
};

// Uppercases `line` in place, then names the command.
Request parse_line(char* line);

Command parse_command(const char* line);

void format_status(const DevStatus* devices, int count, char* out, size_t out_len);

void format_rate(unsigned hz, bool from_pi, char* out, size_t out_len);

}  // namespace protocol
