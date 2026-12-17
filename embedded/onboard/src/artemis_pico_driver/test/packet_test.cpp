// Hardware-free checks of the Pico SNAP and LDP lines. Exits non-zero if anything fails.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "artemis_pico_driver/packet.hpp"

using namespace artemis_pico_driver;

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
    std::printf(
      "FAIL %s:%d: %s = %.9g, expected %.9g (+-%g)\n", file, line, expr, actual, expected, tol);
  }
}

#define CHECK(expr) check((expr), #expr, __FILE__, __LINE__)
#define CHECK_NEAR(actual, expected, tol) \
  checkNear((actual), (expected), (tol), #actual, __FILE__, __LINE__)

uint8_t crc8(const uint8_t * bytes, int len)
{
  uint8_t crc = 0;
  for (int i = 0; i < len; ++i) {
    crc ^= bytes[i];
    for (int bit = 0; bit < 8; ++bit) {
      crc = (crc & 0x80) ? static_cast<uint8_t>((crc << 1) ^ 0x4D)
                         : static_cast<uint8_t>(crc << 1);
    }
  }
  return crc;
}

void putPoint(uint8_t * raw, int index, int dist_mm, int intensity)
{
  uint8_t * sample = raw + 6 + 3 * index;
  sample[0] = static_cast<uint8_t>(dist_mm & 0xFF);
  sample[1] = static_cast<uint8_t>((dist_mm >> 8) & 0xFF);
  sample[2] = static_cast<uint8_t>(intensity);
}

void finish(uint8_t raw[kLd19Bytes], int start_cdeg, int end_cdeg)
{
  raw[0] = 0x54;
  raw[1] = 0x2C;
  raw[4] = static_cast<uint8_t>(start_cdeg & 0xFF);
  raw[5] = static_cast<uint8_t>((start_cdeg >> 8) & 0xFF);
  raw[42] = static_cast<uint8_t>(end_cdeg & 0xFF);
  raw[43] = static_cast<uint8_t>((end_cdeg >> 8) & 0xFF);
  raw[kLd19Bytes - 1] = crc8(raw, kLd19Bytes - 1);
}

std::string hexOf(const uint8_t raw[kLd19Bytes])
{
  static const char digits[] = "0123456789ABCDEF";
  std::string hex(kLd19Bytes * 2, '0');
  for (int i = 0; i < kLd19Bytes; ++i) {
    hex[2 * i] = digits[raw[i] >> 4];
    hex[2 * i + 1] = digits[raw[i] & 0x0F];
  }
  return hex;
}

void testRate()
{
  std::string line = "keep";
  CHECK(!formatRate(0, line));
  CHECK(line == "keep");
  CHECK(!formatRate(2001, line));
  CHECK(formatRate(50, line));
  CHECK(line == "RATE 50\n");
  CHECK(formatRate(1, line));
  CHECK(line == "RATE 1\n");
  CHECK(formatRate(2000, line));
  CHECK(line == "RATE 2000\n");
}

void testSnap()
{
  Snap snap;
  const char * line =
    "SNAP 20 7 0.000000 0.000000 1.000000 0.000000 10.000000 0.000000 25.500000 "
    "1.250000 0.000000 0.500000 0.250000 5 42 900 31.000000";
  CHECK(parseSnap(line, snap));
  CHECK(snap.ms == 20u);
  CHECK(snap.seq == 7u);
  CHECK_NEAR(snap.az_g, 1.0, 1e-6);
  CHECK_NEAR(snap.gy_dps, 10.0, 1e-6);
  CHECK_NEAR(snap.volts[0], 1.25, 1e-6);
  CHECK_NEAR(snap.volts[2], 0.5, 1e-6);
  CHECK(snap.mask == 5);
  CHECK(snap.dist_cm == 42);
  CHECK(snap.strength == 900);
  CHECK_NEAR(accelMps2(snap.az_g), 9.81, 1e-9);
  CHECK_NEAR(gyroRadPerSec(snap.gy_dps), 10.0 * 3.14159265358979323846 / 180.0, 1e-12);
  CHECK(!parseSnap("SNAP 1", snap));
  CHECK(!parseSnap("SNAP 20 7 0 0 1 0 10 0 25 1 0 0.5 0.25 5 42 900 31 extra", snap));
  CHECK(snap.dist_cm == 42);
}

void testLdpAndScan()
{
  uint8_t raw[kLd19Bytes] = {};
  for (int i = 0; i < kLd19Points; ++i) {
    putPoint(raw, i, 1000, 40 + i);
  }
  finish(raw, 0, 1100);
  const std::string line = "LDP 15 " + hexOf(raw);
  uint32_t ms = 0;
  uint8_t decoded[kLd19Bytes] = {};
  CHECK(parseLdp(line.c_str(), ms, decoded));
  CHECK(ms == 15u);
  CHECK(std::memcmp(decoded, raw, kLd19Bytes) == 0);

  Ld19View view;
  CHECK(decodeLd19(decoded, view));
  CHECK(view.start_cdeg == 0);
  CHECK(view.end_cdeg == 1100);
  CHECK(view.points[0].dist_mm == 1000);
  CHECK(view.points[0].angle_cdeg == 0);
  CHECK(view.points[11].angle_cdeg == 1100);
  CHECK(view.points[11].intensity == 51);

  raw[kLd19Bytes - 1] ^= 0xFF;
  CHECK(!decodeLd19(raw, view));

  Revolution revolution;
  std::array<ScanBin, kScanBins> finished{};
  CHECK(decodeLd19(decoded, view));
  CHECK(!revolution.add(view, finished));

  uint8_t later[kLd19Bytes] = {};
  for (int i = 0; i < kLd19Points; ++i) {
    putPoint(later, i, 2000, 1);
  }
  finish(later, 35000, 35900);
  Ld19View high;
  CHECK(decodeLd19(later, high));
  CHECK(!revolution.add(high, finished));

  uint8_t wrapped[kLd19Bytes] = {};
  for (int i = 0; i < kLd19Points; ++i) {
    putPoint(wrapped, i, 500, 2);
  }
  finish(wrapped, 100, 1200);
  Ld19View low;
  CHECK(decodeLd19(wrapped, low));
  CHECK(revolution.add(low, finished));
  CHECK(finished[0].set);
  CHECK_NEAR(finished[0].range_m, 1.0, 1e-6);
  CHECK(finished[11].set);
  CHECK_NEAR(finished[11].range_m, 1.0, 1e-6);
  CHECK(finished[350].set);
  CHECK_NEAR(finished[350].range_m, 2.0, 1e-6);
  CHECK(!finished[180].set);
}

void testLines()
{
  std::string buffer = "SNAP 1\r\nLDP 2 AB\npartial";
  std::string line;
  CHECK(takeLine(buffer, line));
  CHECK(line == "SNAP 1");
  CHECK(takeLine(buffer, line));
  CHECK(line == "LDP 2 AB");
  CHECK(!takeLine(buffer, line));
  CHECK(buffer == "partial");
}

}  // namespace

int main()
{
  testRate();
  testSnap();
  testLdpAndScan();
  testLines();
  if (g_failures != 0) {
    std::printf("%d checks, %d failed\n", g_checks, g_failures);
    return 1;
  }
  std::printf("%d checks, 0 failed\n", g_checks);
  return 0;
}
