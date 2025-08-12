#include "udp_channel.h"
#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>
#include <thread>

namespace anyclick {

UdpChannel::UdpChannel() = default;
UdpChannel::~UdpChannel() { close(); }

bool UdpChannel::connect(const std::string& host, std::uint16_t port) {
  remoteHost = host; remotePort = port; isOpen = true;
  // Minimal receiver on ephemeral port (for MVP, not binding configurable yet)
  std::thread([this]() {
    int sock = ::socket(AF_INET6, SOCK_DGRAM, 0);
    if (sock < 0) return;
    sockaddr_in6 addr{}; addr.sin6_family = AF_INET6; addr.sin6_addr = in6addr_any; addr.sin6_port = htons(0);
    if (::bind(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) { ::close(sock); return; }
    std::vector<std::uint8_t> buf(2048);
    while (isOpen.load()) {
      ssize_t n = ::recv(sock, buf.data(), buf.size(), 0);
      if (n <= 0) break;
      if (receiveCallback) receiveCallback(std::vector<std::uint8_t>(buf.begin(), buf.begin() + n));
    }
    ::close(sock);
  }).detach();
  return true;
}

void UdpChannel::close() {
  isOpen = false;
}

bool UdpChannel::send(const std::uint8_t* data, std::size_t size) {
  if (!isOpen.load()) return false;
  addrinfo hints{}; hints.ai_family = AF_UNSPEC; hints.ai_socktype = SOCK_DGRAM;
  addrinfo* result = nullptr;
  if (getaddrinfo(remoteHost.c_str(), std::to_string(remotePort).c_str(), &hints, &result) != 0) return false;
  int sock = -1;
  for (addrinfo* rp = result; rp != nullptr; rp = rp->ai_next) {
    sock = ::socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
    if (sock == -1) continue;
    ssize_t n = ::sendto(sock, data, size, 0, rp->ai_addr, rp->ai_addrlen);
    ::close(sock);
    if (n == static_cast<ssize_t>(size)) break;
    sock = -1;
  }
  freeaddrinfo(result);
  return sock != -1;
}

void UdpChannel::setReceiveCallback(ReceiveCallback cb) {
  receiveCallback = std::move(cb);
}

}  // namespace anyclick


