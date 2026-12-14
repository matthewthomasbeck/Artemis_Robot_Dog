#include "artemis/actuators/codec.hpp"

namespace artemis::actuators {

int can_id_for_index(int) { return 0; }

bool encode_position(int, double, uint8_t*, size_t&) { return false; }

bool decode_status(int, const uint8_t*, size_t, JointSample&) { return false; }

}  // namespace artemis::actuators
