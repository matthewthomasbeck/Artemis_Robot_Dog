#include "artemis/control/hold.hpp"
#include "artemis/control/policy.hpp"
#include "artemis/safety.hpp"

#include "rclcpp/rclcpp.hpp"

namespace {

// 50 Hz. Subscribes to /artemis/joint_states, /artemis/imu, and /artemis/feet.
// Publishes /artemis/joint_command only after safety::accept.
// Hold until Policy::load succeeds. Isaac uses this same node as the controller.

enum class Mode { Hold, Policy };

class ControlNode : public rclcpp::Node {
 public:
    // tick() is control_hz from the contract. The timer stays unarmed until load() succeeds.
    ControlNode() : Node("control") {}

    void tick() {
        artemis::Observation observation;
        observe(observation);
        std::vector<double> targets;
        if (mode_ == Mode::Hold) {
            hold_.targets(targets);
        } else {
            policy_.infer(observation, targets);
        }
        if (!artemis::safety::accept(observation, targets)) {
            return;
        }
        publish(targets);
    }

 private:
    void observe(artemis::Observation&) {}

    void publish(const std::vector<double>&) {}

    Mode mode_ = Mode::Hold;
    artemis::control::Hold hold_;
    artemis::control::Policy policy_;
};

}  // namespace

int main(int argc, char** argv) {
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<ControlNode>());
    rclcpp::shutdown();
    return 0;
}
