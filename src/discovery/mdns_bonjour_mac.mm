// Real Bonjour-based discovery (simple asynchronous browse + resolve)
#import <Foundation/Foundation.h>
#import <dns_sd.h>
#include <dispatch/dispatch.h>
#include <arpa/inet.h>
#include "service_discovery.h"
#include <atomic>

namespace anyclick {

static constexpr const char* kAnyClickServiceType = "_anyclick._tcp";

class MacBonjourDiscovery : public ServiceDiscovery {
 public:
  MacBonjourDiscovery() = default;
  ~MacBonjourDiscovery() override { stop(); }

  bool startBrowse(DeviceFoundCallback onFound) override {
    callback_ = std::move(onFound);
    browsing_.store(true);
    DNSServiceErrorType err = DNSServiceBrowse(&browseRef_, 0, 0,
                                               kAnyClickServiceType,
                                               "local.",
                                               &MacBonjourDiscovery::OnBrowse,
                                               this);
    if (err != kDNSServiceErr_NoError) {
      browsing_.store(false);
      browseRef_ = nullptr;
      return false;
    }
    // Dispatch callbacks on a background queue so we don't need to pump manually.
    DNSServiceSetDispatchQueue(browseRef_, dispatch_get_global_queue(QOS_CLASS_DEFAULT, 0));
    return true;
  }

  void stop() override {
    if (browseRef_ != nullptr) {
      DNSServiceRefDeallocate(browseRef_);
      browseRef_ = nullptr;
    }
    if (registerRef_ != nullptr) {
      DNSServiceRefDeallocate(registerRef_);
      registerRef_ = nullptr;
    }
    browsing_.store(false);
  }

 private:
  static void OnBrowse(DNSServiceRef /*sdRef*/, DNSServiceFlags flags, uint32_t /*interfaceIndex*/, DNSServiceErrorType errorCode,
                       const char* serviceName, const char* regtype, const char* replyDomain, void* context) {
    auto* self = static_cast<MacBonjourDiscovery*>(context);
    if (!self || errorCode != kDNSServiceErr_NoError) return;
    if (!(flags & kDNSServiceFlagsAdd)) return; // only handle additions for now

    DNSServiceRef resolveRef = nullptr;
    DNSServiceErrorType err = DNSServiceResolve(&resolveRef, 0, 0,
                                                serviceName, regtype, replyDomain,
                                                &MacBonjourDiscovery::OnResolve,
                                                context);
    if (err == kDNSServiceErr_NoError && resolveRef) {
      DNSServiceSetDispatchQueue(resolveRef, dispatch_get_global_queue(QOS_CLASS_DEFAULT, 0));
      // resolveRef will be deallocated in OnResolve
    }
  }

  static void OnResolve(DNSServiceRef sdRef, DNSServiceFlags /*flags*/, uint32_t /*ifaceIdx*/, DNSServiceErrorType errorCode,
                        const char* fullName, const char* hosttarget, uint16_t port, uint16_t /*txtLen*/, const unsigned char* /*txtRecord*/, void* context) {
    auto* self = static_cast<MacBonjourDiscovery*>(context);
    if (sdRef) DNSServiceRefDeallocate(sdRef);
    if (!self || errorCode != kDNSServiceErr_NoError) return;
    if (!self->callback_) return;
    DiscoveredDevice d;
    d.name = fullName ? fullName : "";
    d.host = hosttarget ? hosttarget : "";
    d.port = ntohs(port);
    self->callback_(d);
  }

  DeviceFoundCallback callback_;
  std::atomic<bool> browsing_{false};
  DNSServiceRef browseRef_ = nullptr;
  DNSServiceRef registerRef_ = nullptr;
 
  bool registerService(const std::string& name, std::uint16_t port) override {
    DNSServiceErrorType err = DNSServiceRegister(&registerRef_, 0, 0,
                                                 name.c_str(), kAnyClickServiceType,
                                                 "local.", nullptr, htons(port),
                                                 0, nullptr, nullptr, nullptr);
    if (err != kDNSServiceErr_NoError) {
      registerRef_ = nullptr;
      return false;
    }
    DNSServiceSetDispatchQueue(registerRef_, dispatch_get_global_queue(QOS_CLASS_DEFAULT, 0));
    return true;
  }
};

std::unique_ptr<ServiceDiscovery> createServiceDiscovery() {
#if defined(__APPLE__)
  return std::make_unique<MacBonjourDiscovery>();
#else
  return nullptr;
#endif
}

}  // namespace anyclick


