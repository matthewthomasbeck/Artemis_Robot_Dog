#pragma once

#include "artemis/actuators/codec.hpp"

#include <string>
#include <vector>

// SocketCAN on the CANable. send_position writes twelve position frames.
// read_status collects the 10 ms status period into joint order.
// A non-finite target is dropped. Positions are not clamped: angle limits
// are unmeasured, and the 6 N·m and 430 rpm limits are the drive firmware.
// Isaac applies those same limits inside DCMotorCfg, after the position loop.
// command_delay_s is the plant delay. The Pi does not add a second hold.

namespace artemis::actuators {

class Bus {
 public:
    virtual ~Bus() = default;

    virtual bool open(const std::string& interface) = 0;

    virtual bool send_position(const std::vector<double>& target_rad) = 0;

    virtual bool read_status(std::vector<JointSample>& joints) = 0;
};

class SocketCanBus : public Bus {
 public:
    bool open(const std::string& interface) override;

    bool send_position(const std::vector<double>& target_rad) override;

    bool read_status(std::vector<JointSample>& joints) override;
};

class MockBus : public Bus {
 public:
    bool open(const std::string& interface) override;

    bool send_position(const std::vector<double>& target_rad) override;

    bool read_status(std::vector<JointSample>& joints) override;
};

}  // namespace artemis::actuators
