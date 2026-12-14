#include "artemis/pico/link.hpp"

namespace artemis::pico {

bool Link::open(const std::string&) { return false; }

void Link::poll() {}

bool Link::version_ok() const { return version_ok_; }

const Snap* Link::latest_snap() const { return has_snap_ ? &latest_ : nullptr; }

}  // namespace artemis::pico
