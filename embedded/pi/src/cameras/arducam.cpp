#include "artemis/cameras/arducam.hpp"

namespace artemis::cameras {

Spec Arducam::spec() const { return {}; }

bool Arducam::open() { return false; }

bool Arducam::capture() { return false; }

}  // namespace artemis::cameras
