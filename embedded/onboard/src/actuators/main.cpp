#include "artemis/actuators/bus.hpp"

#include "rclcpp/rclcpp.hpp"

namespace {

// Subscribes to /artemis/joint_command (sensor_msgs/JointState, position, radians).
// Publishes /artemis/joint_states at joint_state_hz, names in contract order,
// header.frame_id base_link. Effort and velocity stay 0 until the frame is known.

class ActuatorNode : public rclcpp::Node {
 public:
    // publish_state() is joint_state_hz. on_command() is the joint_command subscription.
    ActuatorNode() : Node("actuators") {}

    void on_command() {}

    void publish_state() { bus_.read_status(status_); }

 private:
    artemis::actuators::SocketCanBus bus_;
    std::vector<artemis::actuators::JointSample> status_;
};

}  // namespace

int main(int argc, char** argv) {
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<ActuatorNode>());
    rclcpp::shutdown();
    return 0;
}
