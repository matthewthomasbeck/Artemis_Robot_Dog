#pragma once

#include <string>

#include "artemis_edulite_driver/edulite.hpp"

namespace artemis_edulite_driver
{

// SocketCAN on an interface the kernel already brought up. The CANable with
// candlelight firmware is that interface (can0). This class does not set the bitrate.
class SocketCan
{
public:
  enum class Read
  {
    Frame,
    Timeout,
    Down,    // the interface went away or is not up
    Failed,
  };

  SocketCan() = default;
  ~SocketCan();
  SocketCan(const SocketCan &) = delete;
  SocketCan & operator=(const SocketCan &) = delete;

  bool open(const std::string & interface, std::string & error);
  void close();
  bool isOpen() const {return fd_ >= 0;}

  enum class Write
  {
    Ok,
    Again,  // the transmit queue is full; the caller keeps the frame
    Down,
    Failed,
  };

  Read read(CanFrame & frame, int timeout_ms, std::string & error);
  Write write(const CanFrame & frame, std::string & error);

  const std::string & lastError() const {return last_error_;}

private:
  bool fail(const char * what);

  int fd_ = -1;
  std::string last_error_;
};

}  // namespace artemis_edulite_driver
