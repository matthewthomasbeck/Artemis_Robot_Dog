#pragma once

#include <array>
#include <cstdint>
#include <string>

namespace artemis_pico_driver
{

// firmware/src/main.cpp. The Pi sends RATE. The Pico answers with SNAP and LDP.
inline constexpr unsigned kRateMinHz = 1;
inline constexpr unsigned kRateMaxHz = 2000;
inline constexpr double kGravityMps2 = 9.81;
inline constexpr int kLd19Bytes = 47;
inline constexpr int kLd19Points = 12;
inline constexpr int kScanBins = 360;

struct Snap
{
  uint32_t ms = 0;
  uint32_t seq = 0;
  float ax_g = 0;
  float ay_g = 0;
  float az_g = 0;
  float gx_dps = 0;
  float gy_dps = 0;
  float gz_dps = 0;
  float temp_c = 0;
  float volts[4] = {};
  int mask = 0;
  int dist_cm = -1;
  int strength = 0;
  float tfl_temp_c = 0;
};

struct Ld19Point
{
  int angle_cdeg = 0;
  int dist_mm = 0;
  int intensity = 0;
};

struct Ld19View
{
  int start_cdeg = 0;
  int end_cdeg = 0;
  Ld19Point points[kLd19Points] = {};
};

struct ScanBin
{
  float range_m = 0;
  float intensity = 0;
  bool set = false;
};

// "RATE <hz>\n". False when hz is outside 1..2000; line is left unchanged.
bool formatRate(unsigned hz, std::string & line);

// SNAP <ms> <seq> <ax_g> ... <tfl_temp_c>
bool parseSnap(const char * line, Snap & out);

// LDP <ms> <94 hex chars>. raw is the 47 checked bytes.
bool parseLdp(const char * line, uint32_t & ms, uint8_t raw[kLd19Bytes]);

// Header 0x54, 12 points, CRC-8 poly 0x4D over the first 46 bytes.
bool decodeLd19(const uint8_t raw[kLd19Bytes], Ld19View & out);

double accelMps2(float specific_force_g);
double gyroRadPerSec(float dps);

// One degree bins. A packet whose start angle wraps behind the previous start
// finishes the revolution that was in progress, then the new packet starts the next one.
class Revolution
{
public:
  bool add(const Ld19View & view, std::array<ScanBin, kScanBins> & finished);

private:
  std::array<ScanBin, kScanBins> bins_{};
  int last_start_cdeg_ = 0;
  bool have_last_ = false;
  bool any_ = false;
};

// Pull one newline-terminated line out of a byte buffer. The newline is not part of `line`.
bool takeLine(std::string & buffer, std::string & line);

}  // namespace artemis_pico_driver
