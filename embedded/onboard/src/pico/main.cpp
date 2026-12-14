#include "artemis/pico/link.hpp"

#include "rclcpp/rclcpp.hpp"

namespace {

class PicoLinkNode : public rclcpp::Node {
 public:
    // poll() drains bytes already waiting. The Pico's 20 ms snap is the sample clock.
    PicoLinkNode() : Node("pico_link") {}

    void poll() { link_.poll(); }

 private:
    artemis::pico::Link link_;
};

}  // namespace

int main(int argc, char** argv) {
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<PicoLinkNode>());
    rclcpp::shutdown();
    return 0;
}
