#pragma once
#include <string>

namespace anyclick {

struct PairingResult {
  bool success = false;
  std::string displayToken;  // e.g., PIN or QR payload
};

class Pairing {
 public:
  static PairingResult beginEphemeralPairing();
  static bool confirmPairing(const std::string& tokenFromPeer);
};

}  // namespace anyclick


