#include "artemis/safety.hpp"

namespace artemis::safety {

bool fresh(const Observation&) { return false; }

bool accept(const Observation&, const std::vector<double>&) { return false; }

}  // namespace artemis::safety
