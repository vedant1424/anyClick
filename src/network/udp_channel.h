#pragma once
#include "transport.h"
#include <atomic>
#include <string>

namespace anyclick {

class UdpChannel : public Transport {
 public:
  UdpChannel();
  ~UdpChannel() override;

  bool connect(const std::string& host, std::uint16_t port) override;
  void close() override;
  bool send(const std::uint8_t* data, std::size_t size) override;
  void setReceiveCallback(ReceiveCallback cb) override;
  void setClosedCallback(std::function<void()> /*cb*/) override {}

 private:
  ReceiveCallback receiveCallback;
  std::atomic<bool> isOpen{false};
  std::string remoteHost;
  std::uint16_t remotePort = 0;
};

}  // namespace anyclick


