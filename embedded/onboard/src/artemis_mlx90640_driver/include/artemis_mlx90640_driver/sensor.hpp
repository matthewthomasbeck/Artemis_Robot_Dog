#pragma once

#include <string>

#include "artemis_mlx90640_driver/i2c_device.hpp"
#include "artemis_mlx90640_driver/mlx90640.hpp"

namespace artemis_mlx90640_driver
{

enum class Read
{
  Frame,   // one subpage merged into temperatures()
  Retry,   // timeout or a corrupt frame; the device is still open
  Reopen,  // the bus transaction failed
};

// Reads the MLX90640 in chess mode at a programmed refresh code (0 = 0.5 Hz … 4 = 8 Hz).
class Sensor
{
public:
  bool open(int bus, uint8_t address, int refresh_code, float emissivity, std::string & error);
  void close();
  bool isOpen() const {return i2c_.isOpen();}

  Read read(std::string & error);

  const float * temperatures() const {return temperatures_;}
  float ambient() const {return ambient_c_;}
  float voltage() const {return volts_;}
  int subpage() const {return subpage_;}
  bool complete() const {return seen_[0] && seen_[1];}
  const Calibration & calibration() const {return cal_;}

private:
  bool configure(int refresh_code, std::string & error);

  I2cDevice i2c_;
  Calibration cal_{};
  float temperatures_[kPixels] = {};
  bool seen_[2] = {};
  float ambient_c_ = 0;
  float volts_ = 0;
  float emissivity_ = 1;
  int subpage_ = 0;
};

}  // namespace artemis_mlx90640_driver
