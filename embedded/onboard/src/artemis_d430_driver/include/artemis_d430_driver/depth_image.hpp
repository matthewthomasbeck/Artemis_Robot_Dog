#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace artemis_d430_driver
{

// librealsense distortion tags, copied out so the conversion can be tested without the SDK.
enum class Distortion
{
  None,
  BrownConrady,
  InverseBrownConrady,
  KannalaBrandt4,
  Other,
};

struct Intrinsics
{
  int width = 0;
  int height = 0;
  float fx = 0;
  float fy = 0;
  float cx = 0;
  float cy = 0;
  float coeffs[5] = {};
  Distortion distortion = Distortion::None;
};

// The fields of sensor_msgs/CameraInfo, without the ROS type.
struct CameraModel
{
  std::string distortion_model;
  std::vector<double> d;
  std::array<double, 9> k{};
  std::array<double, 9> r{1, 0, 0, 0, 1, 0, 0, 0, 1};
  std::array<double, 12> p{};
};

CameraModel cameraModel(const Intrinsics & intr);

// Z16 depth is `meters_per_unit` metres per count. 0 is no return and stays 0.
// Rows may be padded; `stride_bytes` is the source row step. The output is packed
// little-endian uint16 millimetres, one sample per pixel.
void copyDepthMillimeters(
  const uint16_t * src, int width, int height, int stride_bytes,
  float meters_per_unit, uint16_t * dst);

}  // namespace artemis_d430_driver
