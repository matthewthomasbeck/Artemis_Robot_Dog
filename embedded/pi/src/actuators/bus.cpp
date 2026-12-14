#include "artemis/actuators/bus.hpp"

namespace artemis::actuators {

bool SocketCanBus::open(const std::string&) { return false; }

bool SocketCanBus::send_position(const std::vector<double>&) { return false; }

bool SocketCanBus::read_status(std::vector<JointSample>&) { return false; }

bool MockBus::open(const std::string&) { return false; }

bool MockBus::send_position(const std::vector<double>&) { return false; }

bool MockBus::read_status(std::vector<JointSample>&) { return false; }

}  // namespace artemis::actuators
