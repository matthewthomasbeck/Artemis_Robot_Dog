#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace artemis_mlx90640_driver
{

// One slave on /dev/i2c-N. The MLX90640 uses 16-bit register addresses and
// 16-bit words, MSB first, and a repeated start between the address and the read.
class I2cDevice
{
public:
  I2cDevice() = default;
  ~I2cDevice();
  I2cDevice(const I2cDevice &) = delete;
  I2cDevice & operator=(const I2cDevice &) = delete;

  bool open(int bus, uint8_t address);
  void close();
  bool isOpen() const {return fd_ >= 0;}

  bool writeWord(uint16_t reg, uint16_t value);
  bool readWords(uint16_t reg, uint16_t * words, size_t count);

  const std::string & lastError() const {return last_error_;}

private:
  bool readChunk(uint16_t reg, uint16_t * words, size_t count);
  bool fail(const char * what);

  int fd_ = -1;
  uint8_t address_ = 0;
  std::string last_error_;
};

}  // namespace artemis_mlx90640_driver
