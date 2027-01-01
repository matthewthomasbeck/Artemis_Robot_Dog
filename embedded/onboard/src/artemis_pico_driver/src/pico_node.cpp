#include <atomic>
#include <chrono>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <thread>

#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/imu.hpp>
#include <sensor_msgs/msg/laser_scan.hpp>
#include <sensor_msgs/msg/range.hpp>
#include <std_msgs/msg/bool.hpp>
#include <std_msgs/msg/float64_multi_array.hpp>
#include <std_msgs/msg/u_int16.hpp>

#include "artemis_pico_driver/packet.hpp"
#include "artemis_pico_driver/serial_port.hpp"

namespace artemis_pico_driver
{

namespace
{

using sensor_msgs::msg::Imu;
using sensor_msgs::msg::LaserScan;
using sensor_msgs::msg::Range;
using std_msgs::msg::Bool;
using std_msgs::msg::Float64MultiArray;
using std_msgs::msg::UInt16;

rclcpp::QoS latched()
{
  return rclcpp::QoS(1).transient_local().reliable();
}

constexpr auto kReadWait = std::chrono::milliseconds(50);
constexpr auto kReopenEvery = std::chrono::seconds(1);
constexpr std::size_t kMaxBuffer = 65536;

}  // namespace

// Talks to the Pico over USB serial. control publishes the loop rate and
// STREAM ON or STREAM OFF; this node forwards those as USB lines and does not
// choose a rate of its own. Each SNAP line is published as imu, feet, and
// range. LDP lines assemble one lidar revolution.
class PicoNode : public rclcpp::Node
{
public:
  PicoNode()
  : Node("pico_link")
  {
    port_path_ = declare_parameter("port", std::string("/dev/ttyACM0"));
    rate_topic_ = declare_parameter("rate_topic", std::string("/artemis/pico/rate"));
    stream_topic_ = declare_parameter("stream_topic", std::string("/artemis/pico/stream"));
    imu_frame_ = declare_parameter("imu_frame", std::string("imu_link"));
    range_frame_ = declare_parameter("range_frame", std::string("tfluna_link"));
    lidar_frame_ = declare_parameter("lidar_frame", std::string("lidar_link"));
    range_min_m_ = declare_parameter("range_min_m", 0.2);
    range_max_m_ = declare_parameter("range_max_m", 8.0);
    const double fov_deg = declare_parameter("range_fov_deg", 2.0);
    const double stats_period = declare_parameter("stats_period", 5.0);
    range_fov_rad_ = fov_deg * (3.14159265358979323846 / 180.0);

    const auto sensor_qos = rclcpp::SensorDataQoS();
    imu_pub_ = create_publisher<Imu>("/artemis/imu", sensor_qos);
    feet_pub_ = create_publisher<Float64MultiArray>("/artemis/feet", sensor_qos);
    range_pub_ = create_publisher<Range>("/artemis/range", sensor_qos);
    scan_pub_ = create_publisher<LaserScan>("/artemis/scan", sensor_qos);
    rate_sub_ = create_subscription<UInt16>(
      rate_topic_, latched(),
      [this](const UInt16::ConstSharedPtr msg) {onRate(msg);});
    stream_sub_ = create_subscription<Bool>(
      stream_topic_, latched(),
      [this](const Bool::ConstSharedPtr msg) {onStream(msg);});
    if (stats_period > 0.0) {
      stats_timer_ = create_wall_timer(
        std::chrono::duration<double>(stats_period), [this] {logStats();});
    }
    last_stats_time_ = std::chrono::steady_clock::now();
    RCLCPP_INFO(
      get_logger(), "waiting for %s and %s before the Pico is streamed",
      rate_topic_.c_str(), stream_topic_.c_str());
    worker_ = std::thread([this] {run();});
  }

  ~PicoNode() override
  {
    running_ = false;
    if (worker_.joinable()) {
      worker_.join();
    }
    stopStream();
  }

private:
  void onRate(const UInt16::ConstSharedPtr & msg)
  {
    if (msg->data < kRateMinHz || msg->data > kRateMaxHz) {
      RCLCPP_WARN_THROTTLE(
        get_logger(), *get_clock(), 5000, "RATE %u is outside %u..%u",
        msg->data, kRateMinHz, kRateMaxHz);
      return;
    }
    rate_hz_.store(msg->data);
    rate_fresh_.store(true);
  }

  void onStream(const Bool::ConstSharedPtr & msg)
  {
    stream_on_.store(msg->data);
    stream_seen_.store(true);
    stream_fresh_.store(true);
  }

  void run()
  {
    while (running_ && rclcpp::ok()) {
      if (!port_.isOpen()) {
        std::string error;
        if (!port_.open(port_path_, error)) {
          open_ = false;
          streaming_ = false;
          RCLCPP_WARN_THROTTLE(
            get_logger(), *get_clock(), 10000, "%s (retrying every second)", error.c_str());
          waitToReopen();
          continue;
        }
        open_ = true;
        streaming_ = false;
        buffer_.clear();
        if (rate_hz_.load() != 0) {
          rate_fresh_.store(true);
        }
        if (stream_seen_.load()) {
          stream_fresh_.store(true);
          replay_stream_ = true;
        }
        RCLCPP_INFO(get_logger(), "opened %s", port_path_.c_str());
      }
      sendRate();
      sendStream();
      std::string error;
      const auto got = port_.read(buffer_, static_cast<int>(kReadWait.count()), error);
      if (got == SerialPort::Read::Down || got == SerialPort::Read::Failed) {
        open_ = false;
        streaming_ = false;
        port_.close();
        RCLCPP_WARN_THROTTLE(
          get_logger(), *get_clock(), 10000, "%s (retrying every second)",
          error.empty() ? "Pico serial read failed" : error.c_str());
        waitToReopen();
        continue;
      }
      if (buffer_.size() > kMaxBuffer) {
        buffer_.clear();
        RCLCPP_WARN(get_logger(), "Pico line buffer overflowed; dropped a partial line");
      }
      std::string line;
      while (takeLine(buffer_, line)) {
        handleLine(line);
      }
    }
    open_ = false;
    stopStream();
  }

  void sendRate()
  {
    if (!rate_fresh_.exchange(false)) {
      return;
    }
    const unsigned hz = rate_hz_.load();
    std::string rate;
    std::string error;
    if (!formatRate(hz, rate) || !port_.write(rate, error)) {
      rate_fresh_.store(true);
      if (!error.empty()) {
        RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 5000, "%s", error.c_str());
      }
      return;
    }
    ++rates_sent_;
    RCLCPP_INFO(get_logger(), "Pico RATE %u", hz);
  }

  void sendStream()
  {
    if (!stream_fresh_.exchange(false)) {
      return;
    }
    if (rate_hz_.load() == 0) {
      stream_fresh_.store(true);
      return;
    }
    const bool on = stream_on_.load();
    const bool replay = replay_stream_;
    replay_stream_ = false;
    if (on == streaming_ && !replay) {
      return;
    }
    std::string error;
    const char * line = on ? "STREAM ON\n" : "STREAM OFF\n";
    if (!port_.write(line, error)) {
      stream_fresh_.store(true);
      replay_stream_ = replay;
      RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 5000, "%s", error.c_str());
      return;
    }
    streaming_ = on;
    RCLCPP_INFO(get_logger(), "Pico STREAM %s", on ? "ON" : "OFF");
  }

  void stopStream()
  {
    if (!port_.isOpen() || !streaming_) {
      port_.close();
      return;
    }
    std::string error;
    port_.write("STREAM OFF\n", error);
    streaming_ = false;
    port_.close();
  }

  void handleLine(const std::string & line)
  {
    Snap snap;
    if (parseSnap(line.c_str(), snap)) {
      publishSnap(snap);
      return;
    }
    uint32_t ms = 0;
    uint8_t raw[kLd19Bytes];
    if (parseLdp(line.c_str(), ms, raw)) {
      Ld19View view;
      if (!decodeLd19(raw, view)) {
        ++bad_ldp_;
        return;
      }
      ++ldp_;
      std::array<ScanBin, kScanBins> finished;
      if (revolution_.add(view, finished)) {
        publishScan(finished);
      }
      return;
    }
  }

  void publishSnap(const Snap & snap)
  {
    const auto stamp = now();
    Imu imu;
    imu.header.stamp = stamp;
    imu.header.frame_id = imu_frame_;
    imu.orientation_covariance[0] = -1;
    imu.linear_acceleration.x = accelMps2(snap.ax_g);
    imu.linear_acceleration.y = accelMps2(snap.ay_g);
    imu.linear_acceleration.z = accelMps2(snap.az_g);
    imu.angular_velocity.x = gyroRadPerSec(snap.gx_dps);
    imu.angular_velocity.y = gyroRadPerSec(snap.gy_dps);
    imu.angular_velocity.z = gyroRadPerSec(snap.gz_dps);
    imu_pub_->publish(imu);

    Float64MultiArray feet;
    feet.data = {snap.volts[0], snap.volts[1], snap.volts[2], snap.volts[3]};
    feet_pub_->publish(feet);

    if (snap.dist_cm >= 0) {
      Range range;
      range.header.stamp = stamp;
      range.header.frame_id = range_frame_;
      range.radiation_type = Range::INFRARED;
      range.field_of_view = static_cast<float>(range_fov_rad_);
      range.min_range = static_cast<float>(range_min_m_);
      range.max_range = static_cast<float>(range_max_m_);
      range.range = static_cast<float>(snap.dist_cm) / 100.f;
      range_pub_->publish(range);
    }
    ++snaps_;
  }

  void publishScan(const std::array<ScanBin, kScanBins> & bins)
  {
    LaserScan scan;
    scan.header.stamp = now();
    scan.header.frame_id = lidar_frame_;
    scan.angle_min = 0.f;
    scan.angle_increment = static_cast<float>(3.14159265358979323846 / 180.0);
    scan.angle_max = scan.angle_increment * static_cast<float>(kScanBins - 1);
    scan.range_min = 0.02f;
    scan.range_max = 12.f;
    scan.ranges.assign(kScanBins, std::numeric_limits<float>::infinity());
    scan.intensities.assign(kScanBins, 0.f);
    for (int i = 0; i < kScanBins; ++i) {
      if (!bins[static_cast<size_t>(i)].set) {
        continue;
      }
      scan.ranges[static_cast<size_t>(i)] = bins[static_cast<size_t>(i)].range_m;
      scan.intensities[static_cast<size_t>(i)] = bins[static_cast<size_t>(i)].intensity;
    }
    scan_pub_->publish(scan);
    ++scans_;
  }

  void waitToReopen()
  {
    const auto until = std::chrono::steady_clock::now() + kReopenEvery;
    while (running_ && rclcpp::ok() && std::chrono::steady_clock::now() < until) {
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
    const uint64_t snaps = snaps_;
    const uint64_t scans = scans_;
    const uint64_t snap_delta = snaps - last_snaps_;
    last_snaps_ = snaps;
    if (!open_ && snap_delta == 0) {
      return;
    }
    RCLCPP_INFO(
      get_logger(), "%s %.1f SNAP/s, %llu scans, %llu LDP, %llu bad LDP, %llu RATE sent",
      open_.load() ? "up" : "down", snap_delta / dt,
      static_cast<unsigned long long>(scans),
      static_cast<unsigned long long>(ldp_.load()),
      static_cast<unsigned long long>(bad_ldp_.load()),
      static_cast<unsigned long long>(rates_sent_.load()));
  }

  std::string port_path_;
  std::string rate_topic_;
  std::string stream_topic_;
  std::string imu_frame_;
  std::string range_frame_;
  std::string lidar_frame_;
  double range_min_m_ = 0.2;
  double range_max_m_ = 8.0;
  double range_fov_rad_ = 0.0;

  std::atomic<bool> running_{true};
  std::atomic<bool> open_{false};
  std::atomic<unsigned> rate_hz_{0};
  std::atomic<bool> rate_fresh_{false};
  std::atomic<bool> stream_on_{false};
  std::atomic<bool> stream_seen_{false};
  std::atomic<bool> stream_fresh_{false};
  bool streaming_ = false;
  bool replay_stream_ = false;
  std::string buffer_;
  Revolution revolution_;

  std::atomic<uint64_t> snaps_{0};
  std::atomic<uint64_t> ldp_{0};
  std::atomic<uint64_t> bad_ldp_{0};
  std::atomic<uint64_t> scans_{0};
  std::atomic<uint64_t> rates_sent_{0};
  std::chrono::steady_clock::time_point last_stats_time_;
  uint64_t last_snaps_ = 0;

  SerialPort port_;
  rclcpp::Publisher<Imu>::SharedPtr imu_pub_;
  rclcpp::Publisher<Float64MultiArray>::SharedPtr feet_pub_;
  rclcpp::Publisher<Range>::SharedPtr range_pub_;
  rclcpp::Publisher<LaserScan>::SharedPtr scan_pub_;
  rclcpp::Subscription<UInt16>::SharedPtr rate_sub_;
  rclcpp::Subscription<Bool>::SharedPtr stream_sub_;
  rclcpp::TimerBase::SharedPtr stats_timer_;
  std::thread worker_;
};

}  // namespace artemis_pico_driver

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  int code = 0;
  try {
    rclcpp::spin(std::make_shared<artemis_pico_driver::PicoNode>());
  } catch (const std::exception & e) {
    RCLCPP_FATAL(rclcpp::get_logger("pico_link"), "%s", e.what());
    code = 1;
  }
  rclcpp::shutdown();
  return code;
}
