#include "artemis_pico_driver/packet.hpp"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>

namespace artemis_pico_driver
{

namespace
{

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

int hexNibble(char ch)
{
  if (ch >= '0' && ch <= '9') {
    return ch - '0';
  }
  if (ch >= 'A' && ch <= 'F') {
    return ch - 'A' + 10;
  }
  if (ch >= 'a' && ch <= 'f') {
    return ch - 'a' + 10;
  }
  return -1;
}

int wrapCdeg(int angle)
{
  angle %= 36000;
  if (angle < 0) {
    angle += 36000;
  }
  return angle;
}

}  // namespace

bool formatRate(unsigned hz, std::string & line)
{
  if (hz < kRateMinHz || hz > kRateMaxHz) {
    return false;
  }
  char text[16];
  std::snprintf(text, sizeof(text), "RATE %u\n", hz);
  line = text;
  return true;
}

bool parseSnap(const char * line, Snap & out)
{
  if (line == nullptr) {
    return false;
  }
  Snap snap;
  unsigned int ms = 0;
  unsigned int seq = 0;
  int used = 0;
  const int n = std::sscanf(
    line,
    "SNAP %u %u %f %f %f %f %f %f %f %f %f %f %f %d %d %d %f%n",
    &ms, &seq,
    &snap.ax_g, &snap.ay_g, &snap.az_g,
    &snap.gx_dps, &snap.gy_dps, &snap.gz_dps,
    &snap.temp_c,
    &snap.volts[0], &snap.volts[1], &snap.volts[2], &snap.volts[3],
    &snap.mask, &snap.dist_cm, &snap.strength, &snap.tfl_temp_c,
    &used);
  if (n != 17 || line[used] != '\0') {
    return false;
  }
  snap.ms = ms;
  snap.seq = seq;
  out = snap;
  return true;
}

bool parseLdp(const char * line, uint32_t & ms, uint8_t raw[kLd19Bytes])
{
  if (line == nullptr) {
    return false;
  }
  unsigned long stamp = 0;
  int used = 0;
  if (std::sscanf(line, "LDP %lu %n", &stamp, &used) != 1) {
    return false;
  }
  const char * hex = line + used;
  if (std::strlen(hex) != static_cast<size_t>(kLd19Bytes * 2)) {
    return false;
  }
  uint8_t bytes[kLd19Bytes];
  for (int i = 0; i < kLd19Bytes; ++i) {
    const int hi = hexNibble(hex[2 * i]);
    const int lo = hexNibble(hex[2 * i + 1]);
    if (hi < 0 || lo < 0) {
      return false;
    }
    bytes[i] = static_cast<uint8_t>((hi << 4) | lo);
  }
  std::memcpy(raw, bytes, kLd19Bytes);
  ms = static_cast<uint32_t>(stamp);
  return true;
}

bool decodeLd19(const uint8_t raw[kLd19Bytes], Ld19View & out)
{
  if (raw[0] != 0x54 || raw[1] != 0x2C) {
    return false;
  }
  if (crc8(raw, kLd19Bytes - 1) != raw[kLd19Bytes - 1]) {
    return false;
  }
  Ld19View view;
  view.start_cdeg = raw[4] | (raw[5] << 8);
  view.end_cdeg = raw[42] | (raw[43] << 8);
  int span = view.end_cdeg - view.start_cdeg;
  if (span < 0) {
    span += 36000;
  }
  const double step = static_cast<double>(span) / static_cast<double>(kLd19Points - 1);
  for (int i = 0; i < kLd19Points; ++i) {
    const uint8_t * sample = raw + 6 + 3 * i;
    view.points[i].dist_mm = sample[0] | (sample[1] << 8);
    view.points[i].intensity = sample[2];
    view.points[i].angle_cdeg = wrapCdeg(view.start_cdeg + static_cast<int>(std::lround(step * i)));
  }
  out = view;
  return true;
}

double accelMps2(float specific_force_g)
{
  return static_cast<double>(specific_force_g) * kGravityMps2;
}

double gyroRadPerSec(float dps)
{
  return static_cast<double>(dps) * (3.14159265358979323846 / 180.0);
}

bool Revolution::add(const Ld19View & view, std::array<ScanBin, kScanBins> & finished)
{
  bool closed = false;
  if (have_last_ && view.start_cdeg < last_start_cdeg_ && any_) {
    finished = bins_;
    bins_ = {};
    any_ = false;
    closed = true;
  }
  for (const Ld19Point & point : view.points) {
    const int bin = wrapCdeg(point.angle_cdeg) / 100;
    if (bin < 0 || bin >= kScanBins) {
      continue;
    }
    ScanBin & slot = bins_[static_cast<size_t>(bin)];
    slot.set = true;
    slot.intensity = static_cast<float>(point.intensity);
    slot.range_m = point.dist_mm <= 0
      ? std::numeric_limits<float>::infinity()
      : static_cast<float>(point.dist_mm) / 1000.f;
    any_ = true;
  }
  last_start_cdeg_ = view.start_cdeg;
  have_last_ = true;
  return closed;
}

bool takeLine(std::string & buffer, std::string & line)
{
  const std::size_t end = buffer.find('\n');
  if (end == std::string::npos) {
    return false;
  }
  line.assign(buffer, 0, end);
  if (!line.empty() && line.back() == '\r') {
    line.pop_back();
  }
  buffer.erase(0, end + 1);
  return true;
}

}  // namespace artemis_pico_driver
