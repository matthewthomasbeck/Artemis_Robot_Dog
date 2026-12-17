#include "artemis_edulite_driver/socket_can.hpp"

#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <fcntl.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <cstring>

namespace artemis_edulite_driver
{

namespace
{

bool downed(int err)
{
  return err == ENETDOWN || err == ENODEV || err == ENXIO;
}

}  // namespace

SocketCan::~SocketCan()
{
  close();
}

bool SocketCan::open(const std::string & interface, std::string & error)
{
  close();
  if (interface.empty() || interface.size() >= IFNAMSIZ) {
    last_error_ = "CAN interface name must be 1 to 15 characters";
    error = last_error_;
    return false;
  }
  fd_ = ::socket(PF_CAN, SOCK_RAW | SOCK_CLOEXEC, CAN_RAW);
  if (fd_ < 0) {
    fail("socket");
    error = last_error_;
    return false;
  }
  const int flags = ::fcntl(fd_, F_GETFL, 0);
  if (flags < 0 || ::fcntl(fd_, F_SETFL, flags | O_NONBLOCK) < 0) {
    fail("O_NONBLOCK");
    error = last_error_;
    close();
    return false;
  }

  ifreq request{};
  std::snprintf(request.ifr_name, IFNAMSIZ, "%s", interface.c_str());
  if (ioctl(fd_, SIOCGIFINDEX, &request) < 0) {
    if (errno == ENODEV) {
      last_error_ = "no interface " + interface;
    } else {
      fail("SIOCGIFINDEX");
    }
    close();
    error = last_error_;
    return false;
  }

  sockaddr_can address{};
  address.can_family = AF_CAN;
  address.can_ifindex = request.ifr_ifindex;
  if (bind(fd_, reinterpret_cast<sockaddr *>(&address), sizeof(address)) < 0) {
    fail("bind");
    close();
    error = last_error_;
    return false;
  }

  // Error frames stay off unless asked for. Bus-off and error-passive show up in the stats.
  can_err_mask_t errors = CAN_ERR_MASK;
  if (setsockopt(fd_, SOL_CAN_RAW, CAN_RAW_ERR_FILTER, &errors, sizeof(errors)) < 0) {
    fail("CAN_RAW_ERR_FILTER");
    close();
    error = last_error_;
    return false;
  }
  last_error_.clear();
  error.clear();
  return true;
}

void SocketCan::close()
{
  if (fd_ >= 0) {
    ::close(fd_);
    fd_ = -1;
  }
}

SocketCan::Read SocketCan::read(CanFrame & frame, int timeout_ms, std::string & error)
{
  if (fd_ < 0) {
    error = "CAN socket is not open";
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
  if ((poll_fd.revents & POLLIN) == 0) {
    error = "CAN socket closed";
    return (poll_fd.revents & (POLLERR | POLLHUP | POLLNVAL)) ? Read::Down : Read::Timeout;
  }

  can_frame raw{};
  const ssize_t n = ::read(fd_, &raw, sizeof(raw));
  if (n < 0) {
    if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) {
      return Read::Timeout;
    }
    const int err = errno;
    fail("read");
    error = last_error_;
    return downed(err) ? Read::Down : Read::Failed;
  }
  if (n < static_cast<ssize_t>(sizeof(can_frame))) {
    error = "short CAN read";
    return Read::Failed;
  }

  frame = CanFrame{};
  frame.error = (raw.can_id & CAN_ERR_FLAG) != 0;
  frame.remote = (raw.can_id & CAN_RTR_FLAG) != 0;
  frame.extended = (raw.can_id & CAN_EFF_FLAG) != 0;
  if (frame.error) {
    frame.id = raw.can_id & CAN_ERR_MASK;
  } else if (frame.extended) {
    frame.id = raw.can_id & CAN_EFF_MASK;
  } else {
    frame.id = raw.can_id & CAN_SFF_MASK;
  }
  frame.len = raw.len > 8 ? 8 : raw.len;
  std::memcpy(frame.data, raw.data, frame.len);
  return Read::Frame;
}

SocketCan::Write SocketCan::write(const CanFrame & frame, std::string & error)
{
  if (fd_ < 0) {
    error = "CAN socket is not open";
    return Write::Failed;
  }
  if (frame.len > 8) {
    error = "CAN frame longer than 8 bytes";
    return Write::Failed;
  }
  can_frame raw{};
  if (frame.extended) {
    raw.can_id = (frame.id & CAN_EFF_MASK) | CAN_EFF_FLAG;
  } else {
    raw.can_id = frame.id & CAN_SFF_MASK;
  }
  if (frame.remote) {
    raw.can_id |= CAN_RTR_FLAG;
  }
  raw.len = frame.len;
  std::memcpy(raw.data, frame.data, frame.len);
  const ssize_t n = ::write(fd_, &raw, sizeof(raw));
  if (n == static_cast<ssize_t>(sizeof(raw))) {
    return Write::Ok;
  }
  if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
    error = "CAN transmit queue is full";
    return Write::Again;
  }
  if (n < 0) {
    const int err = errno;
    fail("write");
    error = last_error_;
    return downed(err) ? Write::Down : Write::Failed;
  }
  error = "short CAN write";
  return Write::Failed;
}

bool SocketCan::fail(const char * what)
{
  last_error_ = std::string(what) + ": " + std::strerror(errno);
  return false;
}

}  // namespace artemis_edulite_driver
