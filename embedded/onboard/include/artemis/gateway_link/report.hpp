#pragma once

// The regular camera frame and the sensor and actuator reading for the gateway.
// An operator command arrives here and is not a joint target. CAN stays in actuators/.

namespace artemis::gateway_link {

void publish_frame();

void publish_state();

void accept_command();

}  // namespace artemis::gateway_link
