#pragma once
#include <functional>
#include <thread>
#include <atomic>
#include <vector>

namespace anyclick {

class TcpServer {
 public:
  using ClientHandler = std::function<void(int /*clientSock*/)>;
  TcpServer() = default;
  ~TcpServer();

  bool start(std::uint16_t port, ClientHandler handler);
  void stop();

 private:
  std::atomic<bool> running{false};
  int listenSock = -1;
  std::thread acceptThread;
  ClientHandler handler;
};

}  // namespace anyclick


