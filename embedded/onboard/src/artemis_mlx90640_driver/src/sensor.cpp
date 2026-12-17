#include "artemis_mlx90640_driver/sensor.hpp"

#include <chrono>
#include <cmath>
#include <thread>

namespace artemis_mlx90640_driver
{

namespace
{

constexpr uint16_t kEeprom = 0x2400;
constexpr uint16_t kPixelsAddr = 0x0400;
constexpr uint16_t kAux = 0x0700;
constexpr uint16_t kStatus = 0x8000;
constexpr uint16_t kControl = 0x800D;
constexpr uint16_t kClearStatus = 0x0030;
constexpr uint16_t kDataReady = 0x0008;
constexpr auto kPoll = std::chrono::milliseconds(5);
constexpr auto kWait = std::chrono::seconds(1);

bool subpageCorrupt(const uint16_t * frame)
{
  const int subpage = frame[833] & 1;
  const bool chess = (frame[832] & 0x1000) != 0;
  for (int pixel = 0; pixel < kPixels; ++pixel) {
    if (subpageOf(pixel, chess) == subpage && frame[pixel] == 0x7FFF) {
      return true;
    }
  }
  const int aux[] = {768, 776, 778, 800, 808, 810};
  for (int index : aux) {
    if (frame[index] == 0x7FFF) {
      return true;
    }
  }
  return false;
}

}  // namespace

bool Sensor::configure(int refresh_code, std::string & error)
{
  uint16_t control = 0;
  if (!i2c_.readWords(kControl, &control, 1)) {
    error = i2c_.lastError();
    return false;
  }
  control = static_cast<uint16_t>((control & ~0x0380) | (refresh_code << 7));
  control = static_cast<uint16_t>((control & ~0x0C00) | (cal_.resolution << 10));
  control = static_cast<uint16_t>(control | 0x1000);
  if (!i2c_.writeWord(kControl, control)) {
    error = i2c_.lastError();
    return false;
  }
  uint16_t check = 0;
  if (!i2c_.readWords(kControl, &check, 1)) {
    error = i2c_.lastError();
    return false;
  }
  if (((check >> 7) & 0x7) != refresh_code || (check & 0x1000) == 0) {
    error = "the control register did not take the refresh rate or chess mode";
    return false;
  }
  if (!i2c_.writeWord(kStatus, kClearStatus)) {
    error = i2c_.lastError();
    return false;
  }
  return true;
}

bool Sensor::open(int bus, uint8_t address, int refresh_code, float emissivity, std::string & error)
{
  close();
  if (!i2c_.open(bus, address)) {
    error = i2c_.lastError();
    return false;
  }
  uint16_t ee[kEepromWords];
  if (!i2c_.readWords(kEeprom, ee, kEepromWords)) {
    error = i2c_.lastError();
    i2c_.close();
    return false;
  }
  if (!extractCalibration(ee, cal_, error)) {
    i2c_.close();
    return false;
  }
  emissivity_ = emissivity;
  if (!configure(refresh_code, error)) {
    i2c_.close();
    return false;
  }
  for (float & pixel : temperatures_) {
    pixel = std::nanf("");
  }
  seen_[0] = seen_[1] = false;
  return true;
}

void Sensor::close()
{
  i2c_.close();
  seen_[0] = seen_[1] = false;
}

Read Sensor::read(std::string & error)
{
  const auto deadline = std::chrono::steady_clock::now() + kWait;
  uint16_t status = 0;
  while ((status & kDataReady) == 0) {
    if (!i2c_.readWords(kStatus, &status, 1)) {
      error = i2c_.lastError();
      return Read::Reopen;
    }
    if ((status & kDataReady) != 0) {
      break;
    }
    if (std::chrono::steady_clock::now() >= deadline) {
      error = "no frame within 1 s";
      return Read::Retry;
    }
    std::this_thread::sleep_for(kPoll);
  }

  const int subpage = status & 1;
  if (!i2c_.writeWord(kStatus, kClearStatus)) {
    error = i2c_.lastError();
    return Read::Reopen;
  }

  uint16_t frame[kFrameWords] = {};
  if (!i2c_.readWords(kPixelsAddr, frame, kPixels) ||
    !i2c_.readWords(kAux, frame + kPixels, 64))
  {
    error = i2c_.lastError();
    return Read::Reopen;
  }
  uint16_t control = 0;
  if (!i2c_.readWords(kControl, &control, 1)) {
    error = i2c_.lastError();
    return Read::Reopen;
  }
  frame[832] = control;
  frame[833] = static_cast<uint16_t>(subpage);
  if (subpageCorrupt(frame) || static_cast<int16_t>(frame[778]) == 0) {
    error = "the sensor repeated a subpage before it was read";
    return Read::Retry;
  }

  ambient_c_ = ambientCelsius(frame, cal_);
  volts_ = supplyVolts(frame, cal_);
  fillSubpage(frame, cal_, emissivity_, ambient_c_, temperatures_);
  subpage_ = subpage;
  seen_[subpage] = true;
  if (seen_[0] && seen_[1]) {
    repairBadPixels(temperatures_, cal_, (control & 0x1000) != 0);
  }
  return Read::Frame;
}

}  // namespace artemis_mlx90640_driver
