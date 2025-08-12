#include "tcp_channel.h"
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>
#include <cstring>
#include <thread>
#include <vector>

namespace anyclick {

TcpChannel::TcpChannel() = default;
TcpChannel::~TcpChannel() { close(); }

bool TcpChannel::connect(const std::string& host, std::uint16_t port) {
  addrinfo hints{}; hints.ai_family = AF_UNSPEC; hints.ai_socktype = SOCK_STREAM;
  addrinfo* result = nullptr;
  int rc = getaddrinfo(host.c_str(), std::to_string(port).c_str(), &hints, &result);
  if (rc != 0) return false;

  int sock = -1;
  for (addrinfo* rp = result; rp != nullptr; rp = rp->ai_next) {
    sock = ::socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
    if (sock == -1) continue;
    if (::connect(sock, rp->ai_addr, rp->ai_addrlen) == 0) {
      break;
    }
    ::close(sock);
    sock = -1;
  }
  freeaddrinfo(result);
  if (sock == -1) return false;

  isConnected = true;
  sockfd = sock;
  std::thread([this, sock]() mutable {
    std::vector<std::uint8_t> buf(64 * 1024);
    while (isConnected.load()) {
      ssize_t n = ::recv(sock, buf.data(), buf.size(), 0);
      if (n <= 0) break;
      if (receiveCallback) receiveCallback(std::vector<std::uint8_t>(buf.begin(), buf.begin() + n));
    }
    ::close(sock);
    if (sockfd == sock) sockfd = -1;
    isConnected = false;
    if (onClosed) onClosed();
  }).detach();
  return true;
}

void TcpChannel::close() {
  isConnected = false;
}

bool TcpChannel::send(const std::uint8_t* data, std::size_t size) {
  if (!isConnected.load() || sockfd < 0 || data == nullptr || size == 0) return false;
  const std::uint8_t* p = data;
  std::size_t remaining = size;
  while (remaining > 0) {
    ssize_t n = ::send(sockfd, p, remaining, 0);
    if (n <= 0) return false;
    p += n;
    remaining -= static_cast<std::size_t>(n);
  }
  return true;
}

void TcpChannel::setReceiveCallback(ReceiveCallback cb) {
  receiveCallback = std::move(cb);
}

}  // namespace anyclick


