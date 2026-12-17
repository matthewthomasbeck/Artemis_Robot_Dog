// Hardware-free checks of the D430 depth conversion. Exits non-zero if anything fails.

#include <cmath>
#include <cstdint>
#include <cstdio>

#include "artemis_d430_driver/depth_image.hpp"

using namespace artemis_d430_driver;

namespace
{

int g_checks = 0;
int g_failures = 0;

void check(bool ok, const char * expr, const char * file, int line)
{
  ++g_checks;
  if (!ok) {
    ++g_failures;
    std::printf("FAIL %s:%d: %s\n", file, line, expr);
  }
}

void checkNear(double actual, double expected, double tol, const char * expr, const char * file, int line)
{
  ++g_checks;
  if (!(std::fabs(actual - expected) <= tol)) {
    ++g_failures;
    std::printf("FAIL %s:%d: %s = %.9g, expected %.9g (+-%g)\n", file, line, expr, actual, expected, tol);
  }
}

#define CHECK(expr) check((expr), #expr, __FILE__, __LINE__)
#define CHECK_NEAR(actual, expected, tol) checkNear((actual), (expected), (tol), #actual, __FILE__, __LINE__)

void testIdentityMillimetres()
{
  const uint16_t src[] = {0, 195, 1000, 10000};
  uint16_t dst[4] = {};
  copyDepthMillimeters(src, 4, 1, 8, 0.001f, dst);
  CHECK(dst[0] == 0);
  CHECK(dst[1] == 195);
  CHECK(dst[2] == 1000);
  CHECK(dst[3] == 10000);
}

void testScaledAndClamped()
{
  const uint16_t src[] = {0, 2000, 100};
  uint16_t dst[3] = {};
  copyDepthMillimeters(src, 3, 1, 6, 0.0005f, dst);
  CHECK(dst[0] == 0);
  CHECK(dst[1] == 1000);
  copyDepthMillimeters(src + 2, 1, 1, 2, 1.0f, dst + 2);
  CHECK(dst[2] == 65535);
}

void testPaddedRows()
{
  // Two rows of two samples, each row padded with 0xEEEE.
  const uint16_t src[] = {1000, 0, 0xEEEE, 250, 500, 0xEEEE};
  uint16_t dst[4] = {1, 1, 1, 1};
  copyDepthMillimeters(src, 2, 2, 6, 0.001f, dst);
  CHECK(dst[0] == 1000);
  CHECK(dst[1] == 0);
  CHECK(dst[2] == 250);
  CHECK(dst[3] == 500);
}

void testCameraModel()
{
  Intrinsics intr;
  intr.width = 848;
  intr.height = 480;
  intr.fx = 430.0f;
  intr.fy = 430.0f;
  intr.cx = 424.0f;
  intr.cy = 240.0f;
  intr.coeffs[0] = 0.1f;
  intr.coeffs[1] = -0.2f;
  intr.distortion = Distortion::None;
  const CameraModel none = cameraModel(intr);
  CHECK(none.distortion_model == "plumb_bob");
  CHECK(none.d.size() == 5);
  CHECK(none.d[0] == 0.0 && none.d[4] == 0.0);
  CHECK_NEAR(none.k[0], 430.0, 1e-6);
  CHECK_NEAR(none.k[2], 424.0, 1e-6);
  CHECK_NEAR(none.k[4], 430.0, 1e-6);
  CHECK_NEAR(none.p[0], 430.0, 1e-6);
  CHECK_NEAR(none.p[10], 1.0, 1e-6);
  CHECK_NEAR(none.r[0], 1.0, 1e-6);
  CHECK_NEAR(none.r[4], 1.0, 1e-6);

  intr.distortion = Distortion::InverseBrownConrady;
  intr.coeffs[2] = 0.01f;
  intr.coeffs[3] = -0.02f;
  intr.coeffs[4] = 0.3f;
  const CameraModel brown = cameraModel(intr);
  CHECK(brown.distortion_model == "plumb_bob");
  CHECK(brown.d.size() == 5);
  CHECK_NEAR(brown.d[0], 0.1, 1e-6);
  CHECK_NEAR(brown.d[1], -0.2, 1e-6);
  CHECK_NEAR(brown.d[4], 0.3, 1e-6);

  intr.distortion = Distortion::KannalaBrandt4;
  const CameraModel fisheye = cameraModel(intr);
  CHECK(fisheye.distortion_model == "equidistant");
  CHECK(fisheye.d.size() == 4);
  CHECK_NEAR(fisheye.d[3], -0.02, 1e-6);
}

}  // namespace

int main()
{
  testIdentityMillimetres();
  testScaledAndClamped();
  testPaddedRows();
  testCameraModel();
  std::printf("%d checks, %d failed\n", g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
