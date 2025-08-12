#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <string>

namespace anyclick {

struct DiscoveredDevice {
  std::string name;
  std::string host;
  std::uint16_t port = 0;
};

class ServiceDiscovery {
 public:
  using DeviceFoundCallback = std::function<void(const DiscoveredDevice&)>;
  virtual ~ServiceDiscovery() = default;
  virtual bool startBrowse(DeviceFoundCallback onFound) = 0;
  virtual void stop() = 0;
  virtual bool registerService(const std::string& name, std::uint16_t port) = 0;
};

std::unique_ptr<ServiceDiscovery> createServiceDiscovery();

}  // namespace anyclick


