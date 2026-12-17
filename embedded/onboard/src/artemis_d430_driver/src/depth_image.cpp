#include "artemis_d430_driver/depth_image.hpp"

#include <cmath>
#include <cstring>

namespace artemis_d430_driver
{

namespace
{

uint16_t toMillimetres(uint16_t sample, float meters_per_unit)
{
  if (sample == 0) {
    return 0;
  }
  const double mm = std::lround(static_cast<double>(sample) * meters_per_unit * 1000.0);
  if (mm <= 0.0) {
    return 0;
  }
  if (mm > 65535.0) {
    return 65535;
  }
  return static_cast<uint16_t>(mm);
}

}  // namespace

CameraModel cameraModel(const Intrinsics & intr)
{
  CameraModel model;
  model.k = {intr.fx, 0.0, intr.cx, 0.0, intr.fy, intr.cy, 0.0, 0.0, 1.0};
  model.r = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
  model.p = {intr.fx, 0.0, intr.cx, 0.0, 0.0, intr.fy, intr.cy, 0.0, 0.0, 0.0, 1.0, 0.0};

  // Inverse Brown-Conrady is the model the D4 board usually stores. The ROS
  // camera model has no separate tag for it, so the coefficients go out as plumb_bob.
  if (intr.distortion == Distortion::KannalaBrandt4) {
    model.distortion_model = "equidistant";
    model.d = {intr.coeffs[0], intr.coeffs[1], intr.coeffs[2], intr.coeffs[3]};
    return model;
  }
  model.distortion_model = "plumb_bob";
  if (intr.distortion == Distortion::None) {
    model.d = {0.0, 0.0, 0.0, 0.0, 0.0};
    return model;
  }
  model.d = {intr.coeffs[0], intr.coeffs[1], intr.coeffs[2], intr.coeffs[3], intr.coeffs[4]};
  return model;
}

void copyDepthMillimeters(
  const uint16_t * src, int width, int height, int stride_bytes,
  float meters_per_unit, uint16_t * dst)
{
  if (!src || !dst || width <= 0 || height <= 0) {
    return;
  }
  const int packed = width * static_cast<int>(sizeof(uint16_t));
  if (stride_bytes < packed) {
    stride_bytes = packed;
  }
  const int stride_words = stride_bytes / static_cast<int>(sizeof(uint16_t));
  const bool already_mm = std::abs(static_cast<double>(meters_per_unit) - 0.001) < 1e-9;
  for (int row = 0; row < height; ++row) {
    const uint16_t * in = src + static_cast<size_t>(row) * stride_words;
    uint16_t * out = dst + static_cast<size_t>(row) * width;
    if (already_mm) {
      std::memcpy(out, in, static_cast<size_t>(packed));
    } else {
      for (int col = 0; col < width; ++col) {
        out[col] = toMillimetres(in[col], meters_per_unit);
      }
    }
  }
}

}  // namespace artemis_d430_driver
