#include "artemis/control/policy.hpp"

namespace artemis::control {

bool Policy::load(const std::string&) { return false; }

bool Policy::infer(const Observation&, std::vector<double>&) { return false; }

}  // namespace artemis::control
