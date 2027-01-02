#include <chrono>
#include <stdexcept>
#include <string>

#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <sensor_msgs/msg/imu.hpp>
#include <sensor_msgs/msg/joint_state.hpp>
#include <sensor_msgs/msg/laser_scan.hpp>
#include <sensor_msgs/msg/range.hpp>
#include <std_msgs/msg/bool.hpp>
#include <std_msgs/msg/float32_multi_array.hpp>
#include <std_msgs/msg/float64_multi_array.hpp>
#include <std_msgs/msg/u_int16.hpp>

#include "artemis_control/command.hpp"
#include "artemis_control/config.hpp"
#include "artemis_control/fsm.hpp"
#include "artemis_control/gait.hpp"
#include "artemis_control/health.hpp"
#include "artemis_control/observation.hpp"
#include "artemis_control/robot_state.hpp"

namespace artemis_control
{

namespace
{

using sensor_msgs::msg::Image;
using sensor_msgs::msg::Imu;
using sensor_msgs::msg::JointState;
using sensor_msgs::msg::LaserScan;
using sensor_msgs::msg::Range;
using std_msgs::msg::Bool;
using std_msgs::msg::Float32MultiArray;
using std_msgs::msg::Float64MultiArray;
using std_msgs::msg::UInt16;

rclcpp::QoS latched()
{
  return rclcpp::QoS(1).transient_local().reliable();
}

}  // namespace

// ROS wiring for the 50 Hz control loop. Drivers keep their own rates.
// Tick order: snapshot, health, fsm, gait. Bodies live in those files.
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
    hardware_testing_ = config_.mode != "run";
    fsm_.setHardwareTesting(hardware_testing_);
    health_.setHardwareTesting(hardware_testing_);
    gait_.setHardwareTesting(hardware_testing_);

    rate_pub_ = create_publisher<UInt16>(rate_topic_, latched());
    stream_pub_ = create_publisher<Bool>(stream_topic_, latched());
    observation_pub_ = create_publisher<Float32MultiArray>(
      "/artemis/observation", rclcpp::SensorDataQoS());
    ncs2_pub_ = create_publisher<Float32MultiArray>(
      "/artemis/ncs2/input", rclcpp::SensorDataQoS());
    joint_pub_ = create_publisher<JointState>("/artemis/joint_command", rclcpp::QoS(10));

    const auto sensor_qos = rclcpp::SensorDataQoS();
    imu_sub_ = create_subscription<Imu>(
      "/artemis/imu", sensor_qos,
      [this](const Imu::ConstSharedPtr msg) {state_.onImu(*msg);});
    feet_sub_ = create_subscription<Float64MultiArray>(
      "/artemis/feet", sensor_qos,
      [this](const Float64MultiArray::ConstSharedPtr msg) {state_.onFeet(*msg);});
    range_sub_ = create_subscription<Range>(
      "/artemis/range", sensor_qos,
      [this](const Range::ConstSharedPtr msg) {state_.onRange(*msg);});
    scan_sub_ = create_subscription<LaserScan>(
      "/artemis/scan", sensor_qos,
      [this](const LaserScan::ConstSharedPtr msg) {state_.onScan(*msg);});
    joints_sub_ = create_subscription<JointState>(
      "/artemis/joint_states", sensor_qos,
      [this](const JointState::ConstSharedPtr msg) {state_.onJointStates(*msg);});
    depth_sub_ = create_subscription<Image>(
      "/artemis/depth/image", sensor_qos,
      [this](const Image::ConstSharedPtr msg) {state_.onDepth(*msg);});
    thermal_sub_ = create_subscription<Image>(
      "/artemis/thermal/image", sensor_qos,
      [this](const Image::ConstSharedPtr msg) {state_.onThermal(*msg);});
    ncs2_sub_ = create_subscription<Float32MultiArray>(
      "/artemis/ncs2/output", sensor_qos,
      [this](const Float32MultiArray::ConstSharedPtr msg) {state_.onNcs2Output(*msg);});

    publishPicoRate();
    publishPicoStream(config_.pico_stream);

    const auto period = std::chrono::duration<double>(1.0 / static_cast<double>(config_.rate_hz));
    tick_timer_ = create_wall_timer(
      std::chrono::duration_cast<std::chrono::nanoseconds>(period), [this] {tick();});

    RCLCPP_INFO(
      get_logger(), "mode %s, control %u Hz, Pico RATE %u, STREAM %s",
      config_.mode.c_str(), config_.rate_hz, config_.pico_rate_hz,
      config_.pico_stream ? "ON" : "OFF");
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

  void tick()
  {
    state_.snapshot();
    health_.check(state_, fsm_);
    fsm_.tick(state_, commands_.latest());
    gait_.tick(state_, commands_.latest(), fsm_.mode(), observation_);
    if (gait_.publishObservation()) {
      publishObservation();
    }
    if (gait_.publishNcs2()) {
      publishNcs2();
    }
    if (gait_.publishJoints()) {
      publishJoints();
    }
  }

  void publishObservation()
  {
    Float32MultiArray msg;
    const auto & data = observation_.data();
    msg.data.assign(data.begin(), data.end());
    observation_pub_->publish(msg);
  }

  void publishNcs2()
  {
    Float32MultiArray msg;
    const auto & data = observation_.data();
    msg.data.assign(data.begin(), data.end());
    ncs2_pub_->publish(msg);
  }

  void publishJoints()
  {
    JointState msg;
    msg.header.stamp = now();
    const auto & targets = gait_.jointTargets();
    for (int i = 0; i < kJointCount; ++i) {
      msg.name.emplace_back(kJointNames[static_cast<size_t>(i)]);
      msg.position.push_back(targets[static_cast<size_t>(i)]);
    }
    joint_pub_->publish(msg);
  }

  std::string config_path_;
  std::string rate_topic_;
  std::string stream_topic_;
  RobotConfig config_;
  bool hardware_testing_ = true;

  RobotState state_;
  CommandQueue commands_;
  Observation observation_;
  Fsm fsm_;
  Gait gait_;
  Health health_;

  rclcpp::Publisher<UInt16>::SharedPtr rate_pub_;
  rclcpp::Publisher<Bool>::SharedPtr stream_pub_;
  rclcpp::Publisher<Float32MultiArray>::SharedPtr observation_pub_;
  rclcpp::Publisher<Float32MultiArray>::SharedPtr ncs2_pub_;
  rclcpp::Publisher<JointState>::SharedPtr joint_pub_;
  rclcpp::Subscription<Imu>::SharedPtr imu_sub_;
  rclcpp::Subscription<Float64MultiArray>::SharedPtr feet_sub_;
  rclcpp::Subscription<Range>::SharedPtr range_sub_;
  rclcpp::Subscription<LaserScan>::SharedPtr scan_sub_;
  rclcpp::Subscription<JointState>::SharedPtr joints_sub_;
  rclcpp::Subscription<Image>::SharedPtr depth_sub_;
  rclcpp::Subscription<Image>::SharedPtr thermal_sub_;
  rclcpp::Subscription<Float32MultiArray>::SharedPtr ncs2_sub_;
  rclcpp::TimerBase::SharedPtr tick_timer_;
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
