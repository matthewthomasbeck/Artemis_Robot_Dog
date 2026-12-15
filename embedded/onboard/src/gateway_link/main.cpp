#include "artemis/gateway_link/report.hpp"

#include "rclcpp/rclcpp.hpp"

namespace {

// Pushes the regular camera and the sensor and actuator JSON to the gateway.
// Accepts an operator command from the gateway. Joint targets stay in control.

class GatewayLinkNode : public rclcpp::Node {
 public:
    GatewayLinkNode() : Node("gateway_link") {}

    void tick() {
        artemis::gateway_link::publish_frame();
        artemis::gateway_link::publish_state();
        artemis::gateway_link::accept_command();
    }
};

}  // namespace

int main(int argc, char** argv) {
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<GatewayLinkNode>());
    rclcpp::shutdown();
    return 0;
}
