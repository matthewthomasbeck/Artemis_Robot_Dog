#include "artemis_mlx90640_driver/i2c_device.hpp"

#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <linux/i2c.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <vector>

namespace artemis_mlx90640_driver
{

namespace
{

constexpr size_t kChunkWords = 128;

}  // namespace

I2cDevice::~I2cDevice()
{
  close();
}

bool I2cDevice::open(int bus, uint8_t address)
{
  close();
  const std::string path = "/dev/i2c-" + std::to_string(bus);
  fd_ = ::open(path.c_str(), O_RDWR | O_CLOEXEC);
  if (fd_ < 0) {
    return fail(("open " + path).c_str());
  }
  unsigned long funcs = 0;
  if (ioctl(fd_, I2C_FUNCS, &funcs) < 0) {
    fail("I2C_FUNCS");
    ::close(fd_);
    fd_ = -1;
    return false;
  }
  if ((funcs & I2C_FUNC_I2C) == 0) {
    last_error_ = "this I2C adapter cannot do a repeated start";
    ::close(fd_);
    fd_ = -1;
    return false;
  }
  if (ioctl(fd_, I2C_SLAVE, static_cast<unsigned long>(address)) < 0) {
    fail("I2C_SLAVE");
    ::close(fd_);
    fd_ = -1;
    return false;
  }
  address_ = address;
  last_error_.clear();
  return true;
}

void I2cDevice::close()
{
  if (fd_ >= 0) {
    ::close(fd_);
    fd_ = -1;
  }
}

bool I2cDevice::writeWord(uint16_t reg, uint16_t value)
{
  if (fd_ < 0) {
    last_error_ = "device not open";
    return false;
  }
  uint8_t buf[4] = {
    static_cast<uint8_t>(reg >> 8), static_cast<uint8_t>(reg),
    static_cast<uint8_t>(value >> 8), static_cast<uint8_t>(value)};
  i2c_msg msg{};
  msg.addr = address_;
  msg.flags = 0;
  msg.len = sizeof(buf);
  msg.buf = buf;
  i2c_rdwr_ioctl_data xfer{&msg, 1};
  if (ioctl(fd_, I2C_RDWR, &xfer) != 1) {
    return fail("I2C_RDWR");
  }
  return true;
}

bool I2cDevice::readWords(uint16_t reg, uint16_t * words, size_t count)
{
  size_t done = 0;
  while (done < count) {
    const size_t n = std::min(kChunkWords, count - done);
    if (!readChunk(static_cast<uint16_t>(reg + done), words + done, n)) {
      return false;
    }
    done += n;
  }
  return true;
}

bool I2cDevice::readChunk(uint16_t reg, uint16_t * words, size_t count)
{
  if (fd_ < 0) {
    last_error_ = "device not open";
    return false;
  }
  uint8_t addr[2] = {static_cast<uint8_t>(reg >> 8), static_cast<uint8_t>(reg)};
  std::vector<uint8_t> buf(count * 2);
  i2c_msg msgs[2] = {};
  msgs[0].addr = address_;
  msgs[0].flags = 0;
  msgs[0].len = 2;
  msgs[0].buf = addr;
  msgs[1].addr = address_;
  msgs[1].flags = I2C_M_RD;
  msgs[1].len = static_cast<uint16_t>(buf.size());
  msgs[1].buf = buf.data();
  i2c_rdwr_ioctl_data xfer{msgs, 2};
  if (ioctl(fd_, I2C_RDWR, &xfer) != 2) {
    return fail("I2C_RDWR");
  }
  for (size_t i = 0; i < count; ++i) {
    words[i] = static_cast<uint16_t>((buf[2 * i] << 8) | buf[2 * i + 1]);
  }
  return true;
}

bool I2cDevice::fail(const char * what)
{
  last_error_ = std::string(what) + ": " + std::strerror(errno);
  return false;
}

}  // namespace artemis_mlx90640_driver
