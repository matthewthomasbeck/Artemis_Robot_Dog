#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>

#include <librealsense2/rs.hpp>
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/camera_info.hpp>
#include <sensor_msgs/msg/image.hpp>

#include "artemis_d430_driver/depth_image.hpp"

namespace artemis_d430_driver
{

namespace
{

using sensor_msgs::msg::CameraInfo;
using sensor_msgs::msg::Image;

constexpr auto kFrameWait = std::chrono::milliseconds(500);
constexpr auto kStallReopen = std::chrono::seconds(5);
constexpr auto kReopenEvery = std::chrono::seconds(1);

Distortion distortionOf(rs2_distortion model)
{
  switch (model) {
    case RS2_DISTORTION_NONE:
      return Distortion::None;
    case RS2_DISTORTION_BROWN_CONRADY:
      return Distortion::BrownConrady;
    case RS2_DISTORTION_INVERSE_BROWN_CONRADY:
      return Distortion::InverseBrownConrady;
    case RS2_DISTORTION_KANNALA_BRANDT4:
      return Distortion::KannalaBrandt4;
    default:
      return Distortion::Other;
  }
}

std::string deviceText(const rs2::device & device, rs2_camera_info which)
{
  if (!device.supports(which)) {
    return "";
  }
  return device.get_info(which);
}

}  // namespace

// Streams depth from the D430 module on its D4 board. librealsense sees that
// pair as a D400 USB device. The D4 board computes the depth; this node publishes it.
class D430Node : public rclcpp::Node
{
public:
  D430Node()
  : Node("d430_driver")
  {
    frame_id_ = declare_parameter("frame_id", std::string("depth_link"));
    width_ = static_cast<int>(declare_parameter<int64_t>("width", 848));
    height_ = static_cast<int>(declare_parameter<int64_t>("height", 480));
    fps_ = static_cast<int>(declare_parameter<int64_t>("fps", 30));
    serial_ = declare_parameter("serial", std::string(""));
    emitter_ = declare_parameter("emitter", true);
    const double stats_period = declare_parameter("stats_period", 5.0);

    if (width_ < 1 || height_ < 1) {
      throw std::runtime_error("width and height must be positive");
    }
    if (fps_ < 1 || fps_ > 90) {
      throw std::runtime_error("fps must be in [1, 90]");
    }

    const auto qos = rclcpp::SensorDataQoS();
    image_pub_ = create_publisher<Image>("/artemis/depth/image", qos);
    info_pub_ = create_publisher<CameraInfo>("/artemis/depth/camera_info", qos);
    if (stats_period > 0.0) {
      stats_timer_ = create_wall_timer(
        std::chrono::duration<double>(stats_period), [this] {logStats();});
    }
    last_stats_time_ = std::chrono::steady_clock::now();
    worker_ = std::thread([this] {run();});
  }

  ~D430Node() override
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
      try {
        stream();
      } catch (const rs2::error & e) {
        open_ = false;
        RCLCPP_WARN_THROTTLE(
          get_logger(), *get_clock(), 10000, "%s (retrying every second)", e.what());
        waitToReopen();
      } catch (const std::exception & e) {
        open_ = false;
        RCLCPP_WARN_THROTTLE(
          get_logger(), *get_clock(), 10000, "%s (retrying every second)", e.what());
        waitToReopen();
      }
    }
    open_ = false;
  }

  void stream()
  {
    rs2::config config;
    if (!serial_.empty()) {
      config.enable_device(serial_);
    }
    config.enable_stream(RS2_STREAM_DEPTH, width_, height_, RS2_FORMAT_Z16, fps_);

    rs2::pipeline pipe;
    rs2::pipeline_profile profile = pipe.start(config);
    struct Stop
    {
      rs2::pipeline & pipe;
      ~Stop()
      {
        try {
          pipe.stop();
        } catch (...) {
        }
      }
    } stop{pipe};

    const rs2::device device = profile.get_device();
    const std::string name = deviceText(device, RS2_CAMERA_INFO_NAME);
    const std::string serial = deviceText(device, RS2_CAMERA_INFO_SERIAL_NUMBER);
    const std::string usb = deviceText(device, RS2_CAMERA_INFO_USB_TYPE_DESCRIPTOR);
    RCLCPP_INFO(get_logger(), "RealSense %s serial %s USB %s",
      name.c_str(), serial.c_str(), usb.c_str());
    if (!usb.empty() && usb[0] != '3') {
      RCLCPP_WARN(get_logger(),
        "USB %s will not carry %dx%d at %d Hz; the D430 data wires belong on a USB 3 port",
        usb.c_str(), width_, height_, fps_);
    }

    rs2::depth_sensor sensor = device.first<rs2::depth_sensor>();
    meters_per_unit_ = sensor.get_depth_scale();
    if (!(meters_per_unit_ > 0.0f)) {
      throw std::runtime_error("the depth scale is zero");
    }
    if (sensor.supports(RS2_OPTION_EMITTER_ENABLED)) {
      sensor.set_option(RS2_OPTION_EMITTER_ENABLED, emitter_ ? 1.0f : 0.0f);
    }
    RCLCPP_INFO(get_logger(), "depth unit %.4f mm, emitter %s",
      meters_per_unit_ * 1000.0, emitter_ ? "on" : "off");

    auto video = profile.get_stream(RS2_STREAM_DEPTH).as<rs2::video_stream_profile>();
    const rs2_intrinsics intr = video.get_intrinsics();
    Intrinsics packaged;
    packaged.width = intr.width;
    packaged.height = intr.height;
    packaged.fx = intr.fx;
    packaged.fy = intr.fy;
    packaged.cx = intr.ppx;
    packaged.cy = intr.ppy;
    std::memcpy(packaged.coeffs, intr.coeffs, sizeof(packaged.coeffs));
    packaged.distortion = distortionOf(intr.model);
    model_ = cameraModel(packaged);
    if (packaged.distortion == Distortion::Other) {
      RCLCPP_WARN(get_logger(), "distortion model %d is published as plumb_bob", intr.model);
    }
    if (intr.width != width_ || intr.height != height_) {
      RCLCPP_WARN(get_logger(), "device started %dx%d; parameters asked for %dx%d",
        intr.width, intr.height, width_, height_);
    }

    open_ = true;
    auto last_frame = std::chrono::steady_clock::now();
    while (running_ && rclcpp::ok()) {
      rs2::frameset frames;
      if (!pipe.try_wait_for_frames(&frames, static_cast<unsigned int>(kFrameWait.count()))) {
        if (std::chrono::steady_clock::now() - last_frame > kStallReopen) {
          throw std::runtime_error("no depth frames for 5 s");
        }
        continue;
      }
      rs2::depth_frame depth = frames.get_depth_frame();
      if (!depth) {
        continue;
      }
      last_frame = std::chrono::steady_clock::now();
      publish(depth);
    }
    open_ = false;
  }

  void waitToReopen()
  {
    const auto until = std::chrono::steady_clock::now() + kReopenEvery;
    while (running_ && std::chrono::steady_clock::now() < until) {
      std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
  }

  void publish(const rs2::depth_frame & depth)
  {
    const int width = depth.get_width();
    const int height = depth.get_height();
    const auto stamp = now();
    auto image = std::make_unique<Image>();
    image->header.stamp = stamp;
    image->header.frame_id = frame_id_;
    image->height = static_cast<uint32_t>(height);
    image->width = static_cast<uint32_t>(width);
    image->encoding = "16UC1";
    image->is_bigendian = 0;
    image->step = static_cast<uint32_t>(width * 2);
    image->data.resize(static_cast<size_t>(width) * height * 2);
    copyDepthMillimeters(
      static_cast<const uint16_t *>(depth.get_data()), width, height,
      depth.get_stride_in_bytes(), meters_per_unit_,
      reinterpret_cast<uint16_t *>(image->data.data()));

    const int center = (height / 2) * width + width / 2;
    center_mm_.store(reinterpret_cast<const uint16_t *>(image->data.data())[center]);

    CameraInfo info;
    info.header.stamp = stamp;
    info.header.frame_id = frame_id_;
    info.width = static_cast<uint32_t>(width);
    info.height = static_cast<uint32_t>(height);
    info.distortion_model = model_.distortion_model;
    info.d = model_.d;
    info.k = model_.k;
    info.r = model_.r;
    info.p = model_.p;
    info_pub_->publish(info);
    image_pub_->publish(std::move(image));
    ++frames_;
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
    RCLCPP_INFO(get_logger(), "%.1f Hz, center %u mm", n / dt, center_mm_.load());
  }

  std::string frame_id_;
  std::string serial_;
  int width_ = 848;
  int height_ = 480;
  int fps_ = 30;
  bool emitter_ = true;
  float meters_per_unit_ = 0.001f;
  CameraModel model_;

  std::atomic<bool> running_{true};
  std::atomic<bool> open_{false};
  std::atomic<uint64_t> frames_{0};
  std::atomic<uint16_t> center_mm_{0};
  std::chrono::steady_clock::time_point last_stats_time_;
  uint64_t last_frames_ = 0;

  rclcpp::Publisher<Image>::SharedPtr image_pub_;
  rclcpp::Publisher<CameraInfo>::SharedPtr info_pub_;
  rclcpp::TimerBase::SharedPtr stats_timer_;
  std::thread worker_;
};

}  // namespace artemis_d430_driver

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  int code = 0;
  try {
    rclcpp::spin(std::make_shared<artemis_d430_driver::D430Node>());
  } catch (const std::exception & e) {
    RCLCPP_FATAL(rclcpp::get_logger("d430_driver"), "%s", e.what());
    code = 1;
  }
  rclcpp::shutdown();
  return code;
}
