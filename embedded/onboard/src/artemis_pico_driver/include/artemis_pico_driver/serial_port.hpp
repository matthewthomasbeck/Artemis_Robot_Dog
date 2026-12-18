#pragma once

#include <string>

namespace artemis_pico_driver
{

// USB serial to the Pico's stdio. The baud rate is recorded; the CDC device
// ignores it. This class does not choose the sensor clock.
class SerialPort
{
public:
  enum class Read
  {
    Data,
    Timeout,
    Down,
    Failed,
  };

  SerialPort() = default;
  ~SerialPort();
  SerialPort(const SerialPort &) = delete;
  SerialPort & operator=(const SerialPort &) = delete;

  bool open(const std::string & path, std::string & error);
  void close();
  bool isOpen() const {return fd_ >= 0;}

  bool write(const std::string & bytes, std::string & error);
  Read read(std::string & buffer, int timeout_ms, std::string & error);

  const std::string & lastError() const {return last_error_;}

private:
  bool fail(const char * what);

  int fd_ = -1;
  std::string last_error_;
};

}  // namespace artemis_pico_driver
