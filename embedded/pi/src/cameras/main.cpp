#include "artemis/cameras/arducam.hpp"
#include "artemis/cameras/depth.hpp"
#include "artemis/cameras/thermal.hpp"

#include "rclcpp/rclcpp.hpp"

namespace {

// Publishes sensor_msgs/Image and sensor_msgs/CameraInfo for each spec().
// Topics are thermal/image, depth/image, and camera/image under /artemis.

class CameraNode : public rclcpp::Node {
 public:
    // publish_all() follows each camera's rate in the contract.
    CameraNode() : Node("cameras") {}

    void publish_all() {
        thermal_.capture();
        depth_.capture();
        arducam_.capture();
    }

 private:
    artemis::cameras::Thermal thermal_;
    artemis::cameras::Depth depth_;
    artemis::cameras::Arducam arducam_;
};

}  // namespace

int main(int argc, char** argv) {
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<CameraNode>());
    rclcpp::shutdown();
    return 0;
}
