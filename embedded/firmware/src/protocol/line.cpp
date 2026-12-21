#include "protocol/line.hpp"

#include <cstdio>
#include <cstring>

namespace protocol {

namespace {

void upper(char* text) {
    for (; *text != '\0'; ++text) {
        if (*text >= 'a' && *text <= 'z') {
            *text = static_cast<char>(*text - 'a' + 'A');
        }
    }
}

bool parse_u(const char* text, unsigned& out) {
    if (text[0] < '0' || text[0] > '9') {
        return false;
    }
    unsigned value = 0;
    for (const char* p = text; *p != '\0'; ++p) {
        if (*p < '0' || *p > '9') {
            return false;
        }
        if (value > kRateMaxHz / 10u) {
            return false;
        }
        value = value * 10u + static_cast<unsigned>(*p - '0');
    }
    out = value;
    return true;
}

const char* state_name(DevState state) {
    switch (state) {
        case DevState::Ok:
            return "OK";
        case DevState::NotFound:
            return "NOT_FOUND";
        case DevState::Error:
            return "ERROR";
        default:
            return "NOT_STARTED";
    }
}

}  // namespace

Request parse_line(char* line) {
    Request request;
    if (line == nullptr) {
        return request;
    }
    upper(line);

    if (std::strcmp(line, "PING") == 0) {
        request.command = Command::Ping;
    } else if (std::strcmp(line, "STATUS") == 0) {
        request.command = Command::Status;
    } else if (std::strcmp(line, "INIT") == 0) {
        request.command = Command::Init;
    } else if (std::strcmp(line, "SCAN") == 0) {
        request.command = Command::Scan;
    } else if (std::strcmp(line, "READ") == 0) {
        request.command = Command::Read;
    } else if (std::strcmp(line, "STREAM 1") == 0 || std::strcmp(line, "STREAM ON") == 0) {
        request.command = Command::StreamOn;
    } else if (std::strcmp(line, "STREAM 0") == 0 || std::strcmp(line, "STREAM OFF") == 0) {
        request.command = Command::StreamOff;
    } else if (std::strncmp(line, "RATE", 4) == 0) {
        const char* arg = line + 4;
        if (*arg == '\0') {
            request.command = Command::RateQuery;
            return request;
        }
        if (*arg != ' ') {
            request.command = Command::RateBad;
            return request;
        }
        ++arg;
        if (std::strcmp(arg, "AUTO") == 0) {
            request.command = Command::RateAuto;
            return request;
        }
        unsigned hz = 0;
        if (!parse_u(arg, hz) || hz < kRateMinHz || hz > kRateMaxHz) {
            request.command = Command::RateBad;
            return request;
        }
        request.command = Command::RateSet;
        request.rate_hz = hz;
    }
    return request;
}

Command parse_command(const char* line) {
    if (line == nullptr) {
        return Command::Unknown;
    }
    char copy[80];
    std::snprintf(copy, sizeof(copy), "%s", line);
    return parse_line(copy).command;
}

void format_status(const DevStatus* devices, int count, char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) {
        return;
    }
    int used = std::snprintf(out, out_len, "STATUS");
    if (used < 0 || static_cast<size_t>(used) >= out_len) {
        out[0] = '\0';
        return;
    }
    if (devices != nullptr) {
        for (int i = 0; i < count; ++i) {
            const char* name = devices[i].name != nullptr ? devices[i].name : "?";
            const int wrote = std::snprintf(
                out + used,
                out_len - static_cast<size_t>(used),
                " %s=%s",
                name,
                state_name(devices[i].state));
            if (wrote < 0 || static_cast<size_t>(used + wrote) >= out_len) {
                out[0] = '\0';
                return;
            }
            used += wrote;
        }
    }
    if (static_cast<size_t>(used) + 1 >= out_len) {
        out[0] = '\0';
        return;
    }
    out[used++] = '\n';
    out[used] = '\0';
}

void format_rate(unsigned hz, bool from_pi, char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) {
        return;
    }
    std::snprintf(out, out_len, "RATE %u %s\n", hz, from_pi ? "pi" : "base");
}

}  // namespace protocol
