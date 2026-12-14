#include "artemis/cameras/thermal.hpp"

namespace artemis::cameras {

Spec Thermal::spec() const { return {}; }

bool Thermal::open() { return false; }

bool Thermal::capture() { return false; }

}  // namespace artemis::cameras
