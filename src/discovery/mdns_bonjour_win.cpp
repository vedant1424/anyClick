#include "service_discovery.h"
#include <atomic>
#include <memory>

namespace anyclick {

class WinBonjourDiscovery : public ServiceDiscovery {
 public:
  WinBonjourDiscovery() = default;
  ~WinBonjourDiscovery() override { stop(); }

  bool startBrowse(DeviceFoundCallback onFound) override {
    callback_ = std::move(onFound);
    browsing_.store(true);
    // Stub: Immediately emit a fake device for scaffolding only.
    if (callback_) {
      DiscoveredDevice d{ 
        .name = "Stub-Host-win",
        .host = "127.0.0.1",
        .port = static_cast<std::uint16_t>(5555)
      };
      callback_(d);
    }
    return true;
  }

  void stop() override { browsing_.store(false); }

 private:
  DeviceFoundCallback callback_;
  std::atomic<bool> browsing_{false};
};

std::unique_ptr<ServiceDiscovery> createServiceDiscovery() {
#if defined(_WIN32)
  return std::make_unique<WinBonjourDiscovery>();
#else
  return nullptr;
#endif
}

}  // namespace anyclick


