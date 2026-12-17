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

constexpr auto kReadWait = std::chrono::milliseconds(200);
constexpr auto kReopenEvery = std::chrono::seconds(1);
constexpr char kCodecUnwritten[] =
  "EduLite CAN codec is unwritten; joint commands are not sent and joint states are not published";

}  // namespace

// Opens the CANable's SocketCAN interface and subscribes to joint position commands.
// encodePosition refuses every command until the EduLite manual is transcribed, and
// this node never writes a frame that encode did not produce. Joint states stay
// unpublished until decodeStatus can read a position: a zero array is the calibration pose.
class EduLiteNode : public rclcpp::Node
{
public:
  EduLiteNode()
  : Node("edulite_driver")
  {
    interface_ = declare_parameter("interface", std::string("can0"));
    const double stats_period = declare_parameter("stats_period", 5.0);
    if (interface_.empty() || interface_.size() >= 16) {
      throw std::runtime_error("interface must be 1 to 15 characters");
    }

    command_sub_ = create_subscription<JointState>(
      "/artemis/joint_command", rclcpp::QoS(10),
      [this](const JointState::ConstSharedPtr msg) {onCommand(msg);});
    if (stats_period > 0.0) {
      stats_timer_ = create_wall_timer(
        std::chrono::duration<double>(stats_period), [this] {logStats();});
    }
    last_stats_time_ = std::chrono::steady_clock::now();
    RCLCPP_WARN(get_logger(), "%s", kCodecUnwritten);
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
    {
      std::lock_guard<std::mutex> lock(mutex_);
      const uint64_t revision = ++generation_;
      for (const JointTarget & target : targets) {
        slots_[target.index].position = target.position_rad;
        slots_[target.index].revision = revision;
      }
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

      CanFrame frame;
      std::string error;
      const auto got = bus_.read(frame, static_cast<int>(kReadWait.count()), error);
      if (got == SocketCan::Read::Down || got == SocketCan::Read::Failed) {
        noteDown(error.empty() ? "CAN read failed" : error.c_str());
        continue;
      }
      if (got == SocketCan::Read::Frame) {
        if (frame.error) {
          ++errors_;
        } else {
          ++frames_;
          int index = -1;
          double position = 0;
          // False until the manual's layout is filled in. Nothing is published from it.
          if (decodeStatus(frame, index, position)) {
            ++decoded_;
          }
        }
      }
    }
    open_ = false;
    bus_.close();
  }

  // Encodes the latest command for each joint that has one. A false encode is a
  // drop: the socket is not written. The same command is not retried.
  Send drain()
  {
    std::array<Slot, kJointCount> copy{};
    {
      std::lock_guard<std::mutex> lock(mutex_);
      copy = slots_;
    }
    bool refused = false;
    Send result = Send::Done;
    for (int i = 0; i < kJointCount; ++i) {
      if (copy[static_cast<size_t>(i)].revision <= sent_[static_cast<size_t>(i)]) {
        continue;
      }
      CanFrame frame;
      if (!encodePosition(i, copy[static_cast<size_t>(i)].position, frame)) {
        sent_[static_cast<size_t>(i)] = copy[static_cast<size_t>(i)].revision;
        ++dropped_;
        refused = true;
        continue;
      }
      // encodePosition is the only gate. A false return never reaches the socket.
      if (!bus_.isOpen()) {
        result = Send::Idle;
        break;
      }
      std::string error;
      switch (bus_.write(frame, error)) {
        case SocketCan::Write::Ok:
          sent_[static_cast<size_t>(i)] = copy[static_cast<size_t>(i)].revision;
          break;
        case SocketCan::Write::Again:
          result = Send::Idle;
          break;
        case SocketCan::Write::Down:
          result = Send::Down;
          break;
        case SocketCan::Write::Failed:
          sent_[static_cast<size_t>(i)] = copy[static_cast<size_t>(i)].revision;
          ++send_failures_;
          RCLCPP_WARN_THROTTLE(
            get_logger(), *get_clock(), 5000, "CAN write failed: %s", error.c_str());
          break;
      }
      if (result != Send::Done) {
        break;
      }
    }
    if (refused) {
      RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 5000, "%s", kCodecUnwritten);
    }
    return result;
  }

  void noteDown(const char * why)
  {
    open_ = false;
    bus_.close();
    RCLCPP_WARN_THROTTLE(
      get_logger(), *get_clock(), 10000, "%s (retrying every second)", why);
    waitToReopen();
  }

  void waitToReopen()
  {
    const auto until = std::chrono::steady_clock::now() + kReopenEvery;
    while (running_ && rclcpp::ok() && std::chrono::steady_clock::now() < until) {
      drain();
      std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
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
    const uint64_t errors = errors_;
    const uint64_t dropped = dropped_;
    const uint64_t decoded = decoded_;
    const uint64_t failures = send_failures_;
    const uint64_t frame_delta = frames - last_frames_;
    const uint64_t dropped_delta = dropped - last_dropped_;
    last_frames_ = frames;
    last_dropped_ = dropped;
    if (!open_ && frame_delta == 0 && dropped_delta == 0 && failures == 0) {
      return;
    }
    RCLCPP_INFO(
      get_logger(),
      "%s %.1f frames/s, %llu decoded, %llu bus errors, %llu joint commands not sent, %llu send failures",
      open_.load() ? "up" : "down", frame_delta / dt,
      static_cast<unsigned long long>(decoded),
      static_cast<unsigned long long>(errors),
      static_cast<unsigned long long>(dropped),
      static_cast<unsigned long long>(failures));
  }

  std::string interface_;
  std::mutex mutex_;
  std::array<Slot, kJointCount> slots_{};
  std::array<uint64_t, kJointCount> sent_{};
  uint64_t generation_ = 0;

  std::atomic<bool> running_{true};
  std::atomic<bool> open_{false};
  std::atomic<uint64_t> frames_{0};
  std::atomic<uint64_t> errors_{0};
  std::atomic<uint64_t> decoded_{0};
  std::atomic<uint64_t> dropped_{0};
  std::atomic<uint64_t> send_failures_{0};
  std::chrono::steady_clock::time_point last_stats_time_;
  uint64_t last_frames_ = 0;
  uint64_t last_dropped_ = 0;

  SocketCan bus_;
  rclcpp::Subscription<JointState>::SharedPtr command_sub_;
  rclcpp::TimerBase::SharedPtr stats_timer_;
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
