#include <stdexcept>
#include <string>

#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/bool.hpp>
#include <std_msgs/msg/u_int16.hpp>

#include "artemis_control/config.hpp"

namespace artemis_control
{

namespace
{

using std_msgs::msg::Bool;
using std_msgs::msg::UInt16;

rclcpp::QoS latched()
{
  return rclcpp::QoS(1).transient_local().reliable();
}

}  // namespace

// Reads artemis.yaml and publishes the Pico clock plus STREAM ON or STREAM OFF.
// pico_link forwards those topics as USB serial lines. STREAM OFF on shutdown
// is the software stop.
class ControlNode : public rclcpp::Node
{
public:
  ControlNode()
  : Node("control")
  {
    config_path_ = declare_parameter("config_path", std::string("/ws/config/artemis.yaml"));
    rate_topic_ = declare_parameter("pico_rate_topic", std::string("/artemis/pico/rate"));
    stream_topic_ = declare_parameter("pico_stream_topic", std::string("/artemis/pico/stream"));

    loadConfig();

    rate_pub_ = create_publisher<UInt16>(rate_topic_, latched());
    stream_pub_ = create_publisher<Bool>(stream_topic_, latched());

    publishPicoRate();
    publishPicoStream(config_.pico_stream);

    RCLCPP_INFO(
      get_logger(), "Pico RATE %u, STREAM %s",
      config_.pico_rate_hz, config_.pico_stream ? "ON" : "OFF");
  }

  ~ControlNode() override
  {
    publishPicoStream(false);
  }

private:
  void loadConfig()
  {
    config_ = loadRobotConfig(config_path_);
  }

  void publishPicoRate()
  {
    UInt16 msg;
    msg.data = static_cast<uint16_t>(config_.pico_rate_hz);
    rate_pub_->publish(msg);
  }

  void publishPicoStream(bool on)
  {
    if (!stream_pub_) {
      return;
    }
    Bool msg;
    msg.data = on;
    stream_pub_->publish(msg);
  }

  std::string config_path_;
  std::string rate_topic_;
  std::string stream_topic_;
  RobotConfig config_;

  rclcpp::Publisher<UInt16>::SharedPtr rate_pub_;
  rclcpp::Publisher<Bool>::SharedPtr stream_pub_;
};

}  // namespace artemis_control

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  int code = 0;
  try {
    rclcpp::spin(std::make_shared<artemis_control::ControlNode>());
  } catch (const std::exception & e) {
    RCLCPP_FATAL(rclcpp::get_logger("control"), "%s", e.what());
    code = 1;
  }
  rclcpp::shutdown();
  return code;
}
