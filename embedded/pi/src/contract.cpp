#include "artemis/contract.hpp"

namespace artemis::contract {

bool load(const std::string&) { return false; }

const std::string& topic(const std::string&) {
    static const std::string empty;
    return empty;
}

const std::vector<std::string>& joint_names() {
    static const std::vector<std::string> names;
    return names;
}

int control_hz() { return 0; }

int joint_state_hz() { return 0; }

int observation_size() { return 0; }

double gravity_m_s2() { return 0.0; }

const std::string& firmware_version() {
    static const std::string empty;
    return empty;
}

}  // namespace artemis::contract
