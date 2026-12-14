#pragma once

#include "artemis/pico/protocol.hpp"

#include <string>

// Non-blocking USB serial. poll() reads only the bytes already waiting.
// A whole line is parsed. A partial line waits for the next poll.
// PONG must match contract firmware.version. A mismatch leaves the link closed.
// SNAP becomes /artemis/imu, /artemis/feet, and /artemis/range.
// LDP lines accumulate into /artemis/scan at scan_hz, frame lidar_link.
// front_deg and clockwise are unmeasured, so a scan has no angle limits yet.

namespace artemis::pico {

class Link {
 public:
    bool open(const std::string& port);

    void poll();

    bool version_ok() const;

    const Snap* latest_snap() const;

 private:
    bool open_ = false;
    bool version_ok_ = false;
    Snap latest_{};
    bool has_snap_ = false;
};

}  // namespace artemis::pico
