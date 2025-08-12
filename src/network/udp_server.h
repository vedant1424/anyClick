#pragma once
#include <cstdint>
#include <functional>
#include <atomic>
#include <thread>

namespace anyclick {

class UdpServer {
 public:
  using PacketHandler = std::function<void(const unsigned char*, std::size_t)>;
  UdpServer() = default;
  ~UdpServer();

  bool start(std::uint16_t port, PacketHandler handler);
  void stop();

 private:
  std::atomic<bool> running{false};
  int sockfd = -1;
  std::thread recvThread;
};

}  // namespace anyclick


