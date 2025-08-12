#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace anyclick {

class Transport {
 public:
  using ReceiveCallback = std::function<void(const std::vector<std::uint8_t>&)>;
  virtual ~Transport() = default;
  virtual bool connect(const std::string& host, std::uint16_t port) = 0;
  virtual void close() = 0;
  virtual bool send(const std::uint8_t* data, std::size_t size) = 0;
  virtual void setReceiveCallback(ReceiveCallback cb) = 0;
  virtual void setClosedCallback(std::function<void()> cb) = 0;
};

}  // namespace anyclick


