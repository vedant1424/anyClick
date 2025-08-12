#pragma once
#include "transport.h"
#include <atomic>
#include <mutex>
#include <thread>
#include <vector>

namespace anyclick {

class TcpChannel : public Transport {
 public:
  TcpChannel();
  ~TcpChannel() override;

  bool connect(const std::string& host, std::uint16_t port) override;
  void close() override;
  bool send(const std::uint8_t* data, std::size_t size) override;
  void setReceiveCallback(ReceiveCallback cb) override;
  void setClosedCallback(std::function<void()> cb) override { onClosed = std::move(cb); }
  std::function<void()> onClosed; // notify disconnect

 private:
  ReceiveCallback receiveCallback;
  std::atomic<bool> isConnected{false};
  std::vector<std::uint8_t> recvBuffer;
  int sockfd = -1;
};

}  // namespace anyclick


