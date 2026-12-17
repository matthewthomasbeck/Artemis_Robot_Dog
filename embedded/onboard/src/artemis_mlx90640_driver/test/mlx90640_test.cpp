// Hardware-free checks of the MLX90640 calibration math. Exits non-zero if anything fails.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "artemis_mlx90640_driver/mlx90640.hpp"

using namespace artemis_mlx90640_driver;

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

void testSubpagePattern()
{
  CHECK(subpageOf(0, true) == 0);
  CHECK(subpageOf(1, true) == 1);
  CHECK(subpageOf(32, true) == 1);
  CHECK(subpageOf(33, true) == 0);
  CHECK(subpageOf(0, false) == 0);
  CHECK(subpageOf(32, false) == 1);
}

void testTenths()
{
  CHECK(tenthsCelsius(25.0f) == 250);
  CHECK(tenthsCelsius(-1.2f) == -12);
  CHECK(tenthsCelsius(std::nanf("")) == 0);
  CHECK(tenthsCelsius(4000.0f) == 32767);
  CHECK(tenthsCelsius(-4000.0f) == -32768);
}

void testSupply()
{
  Calibration cal;
  cal.k_vdd = -32;
  cal.vdd_25 = -12288;
  cal.resolution = 2;
  uint16_t frame[kFrameWords] = {};
  frame[832] = static_cast<uint16_t>(2 << 10);
  frame[810] = static_cast<uint16_t>(static_cast<int16_t>(-12256));
  // (raw - vdd25) / kVdd + 3.3 = 32 / -32 + 3.3
  CHECK_NEAR(supplyVolts(frame, cal), 2.3, 1e-4);
}

void testExtractSupply()
{
  std::vector<uint16_t> ee(kEepromWords, 0);
  ee[51] = 0x0180;  // kVdd byte 1, vdd25 byte 128
  ee[50] = 8;       // KtPTAT = 1
  ee[33] = 1000;    // alpha reference, so the scale loop has a finite value
  Calibration cal;
  std::string error;
  CHECK(extractCalibration(ee.data(), cal, error));
  CHECK(error.empty());
  CHECK(cal.k_vdd == 32);
  CHECK(cal.vdd_25 == -12288);
  CHECK_NEAR(cal.kt_ptat, 1.0, 1e-6);
}

// A zero-IR pixel, with the reflected temperature equal to the ambient, is the ambient.
void testZeroIrIsAmbient()
{
  Calibration cal;
  cal.k_vdd = 32;
  cal.vdd_25 = 0;
  cal.resolution = 2;
  cal.kt_ptat = 1;
  cal.kv_ptat = 0;
  cal.alpha_ptat = 8;
  cal.gain = 100;
  cal.alpha[0] = 1;
  cal.calibration_mode = 128;
  cal.v_ptat_25 = 16384;

  uint16_t frame[kFrameWords] = {};
  frame[832] = static_cast<uint16_t>(0x1000 | (2 << 10));
  frame[833] = 0;
  frame[810] = 0;
  frame[800] = 1000;
  frame[768] = 8000;
  frame[778] = 100;
  frame[0] = 0;

  CHECK_NEAR(supplyVolts(frame, cal), 3.3, 1e-4);
  CHECK_NEAR(ambientCelsius(frame, cal), 25.0, 1e-3);

  float pixels[kPixels];
  for (float & pixel : pixels) {
    pixel = -1000.0f;
  }
  fillSubpage(frame, cal, 1.0f, 25.0f, pixels);
  CHECK_NEAR(pixels[0], 25.0, 0.05);
  CHECK_NEAR(pixels[1], -1000.0, 1e-3);
}

}  // namespace

int main()
{
  testSubpagePattern();
  testTenths();
  testSupply();
  testExtractSupply();
  testZeroIrIsAmbient();
  std::printf("%d checks, %d failed\n", g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
