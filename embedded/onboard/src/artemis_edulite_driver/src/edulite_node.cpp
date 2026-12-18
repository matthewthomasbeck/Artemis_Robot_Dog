#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/joint_state.hpp>

#include "artemis_edulite_driver/edulite.hpp"
#include "artemis_edulite_driver/socket_can.hpp"

namespace artemis_edulite_driver
{

namespace
{

using sensor_msgs::msg::JointState;

constexpr auto kReadWait = std::chrono::milliseconds(20);
constexpr auto kReopenEvery = std::chrono::seconds(1);

}  // namespace

// CANable SocketCAN link to the twelve EduLite 05 motors. control publishes
// /artemis/joint_command. The first command for a motor sets position mode,
// writes that angle, then enables the motor. Later commands write loc_ref only.
// Feedback frames are published on /artemis/joint_states. A joint with no
// feedback yet is left out of that message.
class EduLiteNode : public rclcpp::Node
{
public:
  EduLiteNode()
  : Node("edulite_driver")
  {
    interface_ = declare_parameter("interface", std::string("can0"));
    const int64_t host = declare_parameter("host_id", static_cast<int64_t>(kDefaultHostId));
    const double stats_period = declare_parameter("stats_period", 5.0);
    const double publish_hz = declare_parameter("publish_hz", 100.0);
    std::vector<int64_t> motor_ids(kJointCount);
    for (int i = 0; i < kJointCount; ++i) {
      motor_ids[static_cast<size_t>(i)] = i + 1;
    }
    motor_ids = declare_parameter("motor_ids", motor_ids);
    if (interface_.empty() || interface_.size() >= 16) {
      throw std::runtime_error("interface must be 1 to 15 characters");
    }
    if (host < 0 || host > 255) {
      throw std::runtime_error("host_id must be 0 to 255");
    }
    if (publish_hz <= 0.0) {
      throw std::runtime_error("publish_hz must be positive");
    }
    if (static_cast<int>(motor_ids.size()) != kJointCount) {
      throw std::runtime_error("motor_ids needs 12 ids in contracted order");
    }
    host_id_ = static_cast<uint8_t>(host);
    for (int i = 0; i < kJointCount; ++i) {
      const int64_t id = motor_ids[static_cast<size_t>(i)];
      if (id < 1 || id > 127) {
        throw std::runtime_error("motor ids must be 1 to 127");
      }
      for (int j = 0; j < i; ++j) {
        if (motor_ids_[static_cast<size_t>(j)] == static_cast<uint8_t>(id)) {
          throw std::runtime_error("motor ids must be unique");
        }
      }
      motor_ids_[static_cast<size_t>(i)] = static_cast<uint8_t>(id);
    }

    const auto sensor_qos = rclcpp::SensorDataQoS();
    state_pub_ = create_publisher<JointState>("/artemis/joint_states", sensor_qos);
    command_sub_ = create_subscription<JointState>(
      "/artemis/joint_command", rclcpp::QoS(10),
      [this](const JointState::ConstSharedPtr msg) {onCommand(msg);});
    if (stats_period > 0.0) {
      stats_timer_ = create_wall_timer(
        std::chrono::duration<double>(stats_period), [this] {logStats();});
    }
    state_timer_ = create_wall_timer(
      std::chrono::duration<double>(1.0 / publish_hz), [this] {publishState();});
    last_stats_time_ = std::chrono::steady_clock::now();
    RCLCPP_INFO(
      get_logger(),
      "EduLite position loop. Motors stay disabled until a joint command arrives.");
    worker_ = std::thread([this] {run();});
  }

  ~EduLiteNode() override
  {
    running_ = false;
    if (worker_.joinable()) {
      worker_.join();
    }
  }

private:
  struct Slot
  {
    double position = 0;
    uint64_t revision = 0;
  };

  struct Reported
  {
    double position = 0;
    double velocity = 0;
    double effort = 0;
    bool have = false;
  };

  enum class Send
  {
    Idle,
    Done,
    Down,
  };

  void onCommand(const JointState::ConstSharedPtr & msg)
  {
    std::vector<JointTarget> targets;
    std::string error;
    if (!parseCommand(msg->name, msg->position, targets, error)) {
      RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 5000, "%s", error.c_str());
      return;
    }
    if (!error.empty()) {
      RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 5000, "%s", error.c_str());
    }
    if (targets.empty()) {
      return;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    const uint64_t revision = ++generation_;
    for (const JointTarget & target : targets) {
      slots_[target.index].position = target.position_rad;
      slots_[target.index].revision = revision;
    }
  }

  void run()
  {
    while (running_ && rclcpp::ok()) {
      if (drain() == Send::Down) {
        noteDown("CAN interface went down");
        continue;
      }
      if (!bus_.isOpen()) {
        std::string error;
        if (!bus_.open(interface_, error)) {
          open_ = false;
          RCLCPP_WARN_THROTTLE(
            get_logger(), *get_clock(), 10000, "%s (retrying every second)", error.c_str());
          waitToReopen();
          continue;
        }
        open_ = true;
        RCLCPP_INFO(get_logger(), "opened %s", interface_.c_str());
      }

      std::string error;
      const auto got = bus_.read(frameScratch_, static_cast<int>(kReadWait.count()), error);
      if (got == SocketCan::Read::Down || got == SocketCan::Read::Failed) {
        noteDown(error.empty() ? "CAN read failed" : error.c_str());
        continue;
      }
      if (got == SocketCan::Read::Frame) {
        handleFrame(frameScratch_);
        while (bus_.read(frameScratch_, 0, error) == SocketCan::Read::Frame) {
          handleFrame(frameScratch_);
        }
      }
    }
    open_ = false;
    bus_.close();
  }

  void handleFrame(const CanFrame & frame)
  {
    if (frame.error) {
      ++errors_;
      return;
    }
    ++frames_;
    Feedback feedback;
    if (!decodeFeedback(frame, host_id_, feedback)) {
      return;
    }
    const int joint = jointOf(feedback.motor_id);
    if (joint < 0) {
      return;
    }
    {
      std::lock_guard<std::mutex> lock(state_mutex_);
      reported_[static_cast<size_t>(joint)].position = feedback.position_rad;
      reported_[static_cast<size_t>(joint)].velocity = feedback.velocity_rad_s;
      reported_[static_cast<size_t>(joint)].effort = feedback.torque_nm;
      reported_[static_cast<size_t>(joint)].have = true;
    }
    ++decoded_;
    if (feedback.faults != 0) {
      RCLCPP_WARN_THROTTLE(
        get_logger(), *get_clock(), 5000, "motor %u faults 0x%02x",
        feedback.motor_id, feedback.faults);
    }
  }

  // Setup sends one frame and returns, so a read can run between mode, loc_ref,
  // and enable. After a motor is enabled, every joint with a new position is
  // written in the same pass.
  Send drain()
  {
    std::array<Slot, kJointCount> copy{};
    {
      std::lock_guard<std::mutex> lock(mutex_);
      copy = slots_;
    }
    if (!bus_.isOpen()) {
      return Send::Idle;
    }
    for (int i = 0; i < kJointCount; ++i) {
      if (copy[static_cast<size_t>(i)].revision == 0) {
        continue;
      }
      const uint8_t motor = motor_ids_[static_cast<size_t>(i)];
      CanFrame frame;
      if (!mode_sent_[static_cast<size_t>(i)]) {
        encodeRunModePosition(host_id_, motor, frame);
        const Send result = writeFrame(frame);
        if (result == Send::Done) {
          mode_sent_[static_cast<size_t>(i)] = true;
        }
        return result;
      }
      if (copy[static_cast<size_t>(i)].revision != ref_at_[static_cast<size_t>(i)]) {
        if (!encodeLocRef(host_id_, motor, copy[static_cast<size_t>(i)].position, frame)) {
          ++dropped_;
          ref_at_[static_cast<size_t>(i)] = copy[static_cast<size_t>(i)].revision;
          continue;
        }
        const Send result = writeFrame(frame);
        if (result != Send::Done) {
          return result;
        }
        ref_at_[static_cast<size_t>(i)] = copy[static_cast<size_t>(i)].revision;
        if (!enabled_[static_cast<size_t>(i)]) {
          return Send::Done;
        }
        continue;
      }
      if (!enabled_[static_cast<size_t>(i)]) {
        encodeEnable(host_id_, motor, frame);
        const Send result = writeFrame(frame);
        if (result == Send::Done) {
          enabled_[static_cast<size_t>(i)] = true;
        }
        return result;
      }
    }
    return Send::Done;
  }

  Send writeFrame(const CanFrame & frame)
  {
    std::string error;
    switch (bus_.write(frame, error)) {
      case SocketCan::Write::Ok:
        return Send::Done;
      case SocketCan::Write::Again:
        return Send::Idle;
      case SocketCan::Write::Down:
        return Send::Down;
      case SocketCan::Write::Failed:
        ++send_failures_;
        RCLCPP_WARN_THROTTLE(
          get_logger(), *get_clock(), 5000, "CAN write failed: %s", error.c_str());
        return Send::Idle;
    }
    return Send::Idle;
  }

  void noteDown(const char * why)
  {
    open_ = false;
    bus_.close();
    for (int i = 0; i < kJointCount; ++i) {
      mode_sent_[static_cast<size_t>(i)] = false;
      enabled_[static_cast<size_t>(i)] = false;
      ref_at_[static_cast<size_t>(i)] = 0;
    }
    RCLCPP_WARN_THROTTLE(
      get_logger(), *get_clock(), 10000, "%s (retrying every second)", why);
    waitToReopen();
  }

  void waitToReopen()
  {
    const auto until = std::chrono::steady_clock::now() + kReopenEvery;
    while (running_ && rclcpp::ok() && std::chrono::steady_clock::now() < until) {
      std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
  }

  void publishState()
  {
    std::array<Reported, kJointCount> copy{};
    {
      std::lock_guard<std::mutex> lock(state_mutex_);
      copy = reported_;
    }
    JointState state;
    state.header.stamp = now();
    for (int i = 0; i < kJointCount; ++i) {
      if (!copy[static_cast<size_t>(i)].have) {
        continue;
      }
      state.name.emplace_back(kJointNames[static_cast<size_t>(i)]);
      state.position.push_back(copy[static_cast<size_t>(i)].position);
      state.velocity.push_back(copy[static_cast<size_t>(i)].velocity);
      state.effort.push_back(copy[static_cast<size_t>(i)].effort);
    }
    if (state.name.empty()) {
      return;
    }
    state_pub_->publish(state);
  }

  void logStats()
  {
    const auto t = std::chrono::steady_clock::now();
    const double dt = std::chrono::duration<double>(t - last_stats_time_).count();
    last_stats_time_ = t;
    if (dt <= 0.0) {
      return;
    }
    const uint64_t frames = frames_;
    const uint64_t frame_delta = frames - last_frames_;
    last_frames_ = frames;
    if (!open_ && frame_delta == 0) {
      return;
    }
    RCLCPP_INFO(
      get_logger(), "%s %.1f frames/s, %llu feedback, %llu bus errors, %llu send failures",
      open_.load() ? "up" : "down", frame_delta / dt,
      static_cast<unsigned long long>(decoded_.load()),
      static_cast<unsigned long long>(errors_.load()),
      static_cast<unsigned long long>(send_failures_.load()));
  }

  int jointOf(uint8_t motor_id) const
  {
    for (int i = 0; i < kJointCount; ++i) {
      if (motor_ids_[static_cast<size_t>(i)] == motor_id) {
        return i;
      }
    }
    return -1;
  }

  std::string interface_;
  uint8_t host_id_ = kDefaultHostId;
  std::array<uint8_t, kJointCount> motor_ids_{};
  std::mutex mutex_;
  std::array<Slot, kJointCount> slots_{};
  uint64_t generation_ = 0;
  std::array<bool, kJointCount> mode_sent_{};
  std::array<bool, kJointCount> enabled_{};
  std::array<uint64_t, kJointCount> ref_at_{};

  std::mutex state_mutex_;
  std::array<Reported, kJointCount> reported_{};

  std::atomic<bool> running_{true};
  std::atomic<bool> open_{false};
  std::atomic<uint64_t> frames_{0};
  std::atomic<uint64_t> errors_{0};
  std::atomic<uint64_t> decoded_{0};
  std::atomic<uint64_t> dropped_{0};
  std::atomic<uint64_t> send_failures_{0};
  std::chrono::steady_clock::time_point last_stats_time_;
  uint64_t last_frames_ = 0;

  CanFrame frameScratch_{};
  SocketCan bus_;
  rclcpp::Publisher<JointState>::SharedPtr state_pub_;
  rclcpp::Subscription<JointState>::SharedPtr command_sub_;
  rclcpp::TimerBase::SharedPtr stats_timer_;
  rclcpp::TimerBase::SharedPtr state_timer_;
  std::thread worker_;
};

}  // namespace artemis_edulite_driver

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  int code = 0;
  try {
    rclcpp::spin(std::make_shared<artemis_edulite_driver::EduLiteNode>());
  } catch (const std::exception & e) {
    RCLCPP_FATAL(rclcpp::get_logger("edulite_driver"), "%s", e.what());
    code = 1;
  }
  rclcpp::shutdown();
  return code;
}
