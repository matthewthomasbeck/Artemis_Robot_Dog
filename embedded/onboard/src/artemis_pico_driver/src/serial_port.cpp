#include "artemis_pico_driver/serial_port.hpp"

#include <fcntl.h>
#include <poll.h>
#include <termios.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>

namespace artemis_pico_driver
{

namespace
{

bool downed(int err)
{
  return err == ENXIO || err == EIO || err == ENODEV || err == EBADF;
}

}  // namespace

SerialPort::~SerialPort()
{
  close();
}

bool SerialPort::open(const std::string & path, std::string & error)
{
  close();
  fd_ = ::open(path.c_str(), O_RDWR | O_NOCTTY | O_CLOEXEC | O_NONBLOCK);
  if (fd_ < 0) {
    fail("open");
    error = last_error_;
    return false;
  }
  termios tio{};
  if (tcgetattr(fd_, &tio) < 0) {
    fail("tcgetattr");
    error = last_error_;
    close();
    return false;
  }
  cfmakeraw(&tio);
  cfsetispeed(&tio, B115200);
  cfsetospeed(&tio, B115200);
  tio.c_cflag |= CLOCAL | CREAD;
  tio.c_cc[VMIN] = 0;
  tio.c_cc[VTIME] = 0;
  if (tcsetattr(fd_, TCSANOW, &tio) < 0) {
    fail("tcsetattr");
    error = last_error_;
    close();
    return false;
  }
  last_error_.clear();
  error.clear();
  return true;
}

void SerialPort::close()
{
  if (fd_ >= 0) {
    ::close(fd_);
    fd_ = -1;
  }
}

bool SerialPort::write(const std::string & bytes, std::string & error)
{
  if (fd_ < 0) {
    error = "serial port is not open";
    return false;
  }
  std::size_t sent = 0;
  while (sent < bytes.size()) {
    const ssize_t n = ::write(fd_, bytes.data() + sent, bytes.size() - sent);
    if (n > 0) {
      sent += static_cast<std::size_t>(n);
      continue;
    }
    if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
      pollfd poll_fd{};
      poll_fd.fd = fd_;
      poll_fd.events = POLLOUT;
      if (::poll(&poll_fd, 1, 200) <= 0) {
        error = "serial write timed out";
        return false;
      }
      continue;
    }
    fail("write");
    error = last_error_;
    return false;
  }
  return true;
}

SerialPort::Read SerialPort::read(std::string & buffer, int timeout_ms, std::string & error)
{
  if (fd_ < 0) {
    error = "serial port is not open";
    return Read::Failed;
  }
  pollfd poll_fd{};
  poll_fd.fd = fd_;
  poll_fd.events = POLLIN;
  const int waited = ::poll(&poll_fd, 1, timeout_ms);
  if (waited == 0) {
    return Read::Timeout;
  }
  if (waited < 0) {
    if (errno == EINTR) {
      return Read::Timeout;
    }
    const int err = errno;
    fail("poll");
    error = last_error_;
    return downed(err) ? Read::Down : Read::Failed;
  }
  char chunk[512];
  const ssize_t n = ::read(fd_, chunk, sizeof(chunk));
  if (n > 0) {
    buffer.append(chunk, static_cast<std::size_t>(n));
    return Read::Data;
  }
  if (n == 0) {
    error = "Pico serial port closed";
    return Read::Down;
  }
  if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) {
    return Read::Timeout;
  }
  const int err = errno;
  fail("read");
  error = last_error_;
  return downed(err) ? Read::Down : Read::Failed;
}

bool SerialPort::fail(const char * what)
{
  last_error_ = std::string(what) + ": " + std::strerror(errno);
  return false;
}

}  // namespace artemis_pico_driver
