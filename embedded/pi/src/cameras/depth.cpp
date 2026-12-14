#include "artemis/cameras/depth.hpp"

namespace artemis::cameras {

Spec Depth::spec() const { return {}; }

bool Depth::open() { return false; }

bool Depth::capture() { return false; }

}  // namespace artemis::cameras
