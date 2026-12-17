#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>

#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/camera_info.hpp>
#include <sensor_msgs/msg/image.hpp>

#include "artemis_mlx90640_driver/sensor.hpp"

namespace artemis_mlx90640_driver
{

namespace
{

using sensor_msgs::msg::CameraInfo;
using sensor_msgs::msg::Image;

constexpr int kWidth = 32;
constexpr int kHeight = 24;
constexpr auto kReopenEvery = std::chrono::seconds(1);

int refreshCode(double hz)
{
  const double rates[] = {0.5, 1, 2, 4, 8, 16, 32, 64};
  for (int i = 0; i < 8; ++i) {
    if (std::fabs(hz - rates[i]) < 0.01) {
      return i;
    }
  }
  throw std::runtime_error("refresh_hz must be 0.5, 1, 2, 4, 8, 16, 32 or 64");
}

double focalLength(int pixels, double fov_deg)
{
  return (pixels / 2.0) / std::tan(fov_deg * M_PI / 180.0 / 2.0);
}

}  // namespace

// Reads the MLX90640 on a background thread. Each message is the full 32x24
// frame: the subpage that just arrived, plus the other subpage from the
// previous read. Nothing is published until both subpages have arrived once.
class Mlx90640Node : public rclcpp::Node
{
public:
  Mlx90640Node()
  : Node("mlx90640_driver")
  {
    frame_id_ = declare_parameter("frame_id", std::string("thermal_link"));
    bus_ = static_cast<int>(declare_parameter<int64_t>("bus", 1));
    const auto address = declare_parameter<int64_t>("address", 0x33);
    refresh_code_ = refreshCode(declare_parameter("refresh_hz", 8.0));
    emissivity_ = declare_parameter("emissivity", 0.95);
    horizontal_fov_deg_ = declare_parameter("horizontal_fov_deg", 110.0);
    vertical_fov_deg_ = declare_parameter("vertical_fov_deg", 75.0);
    const double stats_period = declare_parameter("stats_period", 5.0);

    if (address < 0x03 || address > 0x77) {
      throw std::runtime_error("address must be a 7-bit I2C address, 0x33 for this module");
    }
    if (!(emissivity_ > 0.0 && emissivity_ <= 1.0)) {
      throw std::runtime_error("emissivity must be in (0, 1]");
    }
    if (!(horizontal_fov_deg_ > 0.0 && horizontal_fov_deg_ < 180.0) ||
      !(vertical_fov_deg_ > 0.0 && vertical_fov_deg_ < 180.0))
    {
      throw std::runtime_error("horizontal_fov_deg and vertical_fov_deg must be in (0, 180)");
    }
    address_ = static_cast<uint8_t>(address);

    const auto qos = rclcpp::SensorDataQoS();
    image_pub_ = create_publisher<Image>("/artemis/thermal/image", qos);
    info_pub_ = create_publisher<CameraInfo>("/artemis/thermal/camera_info", qos);
    if (stats_period > 0.0) {
      stats_timer_ = create_wall_timer(
        std::chrono::duration<double>(stats_period), [this] {logStats();});
    }
    last_stats_time_ = std::chrono::steady_clock::now();
    worker_ = std::thread([this] {run();});
  }

  ~Mlx90640Node() override
  {
    running_ = false;
    if (worker_.joinable()) {
      worker_.join();
    }
  }

private:
  void run()
  {
    while (running_ && rclcpp::ok()) {
      if (!sensor_.isOpen()) {
        std::string error;
        if (!sensor_.open(bus_, address_, refresh_code_, static_cast<float>(emissivity_), error)) {
          RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 10000, "%s (retrying every second)", error.c_str());
          waitToReopen();
          continue;
        }
        const Calibration & cal = sensor_.calibration();
        int broken = 0;
        int outlier = 0;
        while (broken < 5 && cal.broken[broken] != 0xFFFF) {
          ++broken;
        }
        while (outlier < 5 && cal.outlier[outlier] != 0xFFFF) {
          ++outlier;
        }
        open_ = true;
        RCLCPP_INFO(get_logger(), "MLX90640 on i2c-%d address 0x%02x, %d broken pixels, %d outliers",
          bus_, address_, broken, outlier);
        if (cal.too_many_bad || cal.adjacent_bad) {
          RCLCPP_WARN(get_logger(), "EEPROM reports adjacent or more than four bad pixels");
        }
      }

      std::string error;
      const Read result = sensor_.read(error);
      if (result == Read::Frame) {
        if (sensor_.complete()) {
          publish();
        }
      } else if (result == Read::Reopen) {
        RCLCPP_ERROR(get_logger(), "%s; reopening the sensor", error.c_str());
        open_ = false;
        sensor_.close();
        waitToReopen();
      } else {
        RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 10000, "%s", error.c_str());
      }
    }
    open_ = false;
    sensor_.close();
  }

  void waitToReopen()
  {
    const auto until = std::chrono::steady_clock::now() + kReopenEvery;
    while (running_ && std::chrono::steady_clock::now() < until) {
      std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
  }

  void publish()
  {
    const auto stamp = now();
    auto image = std::make_unique<Image>();
    image->header.stamp = stamp;
    image->header.frame_id = frame_id_;
    image->height = kHeight;
    image->width = kWidth;
    image->encoding = "mono16";
    image->is_bigendian = 0;
    image->step = kWidth * 2;
    image->data.resize(static_cast<size_t>(kWidth) * kHeight * 2);
    const float * pixels = sensor_.temperatures();
    for (int i = 0; i < kPixels; ++i) {
      const auto bits = static_cast<uint16_t>(tenthsCelsius(pixels[i]));
      image->data[static_cast<size_t>(2 * i)] = static_cast<uint8_t>(bits);
      image->data[static_cast<size_t>(2 * i + 1)] = static_cast<uint8_t>(bits >> 8);
    }
    info_pub_->publish(infoFor(stamp));
    image_pub_->publish(std::move(image));
    ++frames_;
    ambient_tenths_.store(tenthsCelsius(sensor_.ambient()));
    millivolts_.store(static_cast<int>(std::lround(sensor_.voltage() * 1000.0)));
  }

  CameraInfo infoFor(const builtin_interfaces::msg::Time & stamp) const
  {
    CameraInfo info;
    info.header.stamp = stamp;
    info.header.frame_id = frame_id_;
    info.width = kWidth;
    info.height = kHeight;
    info.distortion_model = "plumb_bob";
    info.d = {0.0, 0.0, 0.0, 0.0, 0.0};
    const double fx = focalLength(kWidth, horizontal_fov_deg_);
    const double fy = focalLength(kHeight, vertical_fov_deg_);
    const double cx = kWidth / 2.0;
    const double cy = kHeight / 2.0;
    info.k = {fx, 0.0, cx, 0.0, fy, cy, 0.0, 0.0, 1.0};
    info.r = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
    info.p = {fx, 0.0, cx, 0.0, 0.0, fy, cy, 0.0, 0.0, 0.0, 1.0, 0.0};
    return info;
  }

  void logStats()
  {
    const auto t = std::chrono::steady_clock::now();
    const double dt = std::chrono::duration<double>(t - last_stats_time_).count();
    last_stats_time_ = t;
    const uint64_t frames = frames_;
    const uint64_t n = frames - last_frames_;
    last_frames_ = frames;
    if (!open_ || n == 0) {
      return;
    }
    RCLCPP_INFO(get_logger(), "%.1f Hz, ambient %.1f C, supply %.2f V",
      n / dt, ambient_tenths_.load() / 10.0, millivolts_.load() / 1000.0);
  }

  std::string frame_id_;
  int bus_ = 1;
  uint8_t address_ = 0x33;
  int refresh_code_ = 4;
  double emissivity_ = 0.95;
  double horizontal_fov_deg_ = 110;
  double vertical_fov_deg_ = 75;

  Sensor sensor_;
  std::atomic<bool> running_{true};
  std::atomic<bool> open_{false};
  std::atomic<uint64_t> frames_{0};
  std::atomic<int> ambient_tenths_{0};
  std::atomic<int> millivolts_{0};
  std::chrono::steady_clock::time_point last_stats_time_;
  uint64_t last_frames_ = 0;

  rclcpp::Publisher<Image>::SharedPtr image_pub_;
  rclcpp::Publisher<CameraInfo>::SharedPtr info_pub_;
  rclcpp::TimerBase::SharedPtr stats_timer_;
  std::thread worker_;
};

}  // namespace artemis_mlx90640_driver

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  int code = 0;
  try {
    rclcpp::spin(std::make_shared<artemis_mlx90640_driver::Mlx90640Node>());
  } catch (const std::exception & e) {
    RCLCPP_FATAL(rclcpp::get_logger("mlx90640_driver"), "%s", e.what());
    code = 1;
  }
  rclcpp::shutdown();
  return code;
}
