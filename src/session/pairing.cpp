#include "pairing.h"
#include <random>

namespace anyclick {

static std::string generatePin() {
  std::random_device rd;
  std::mt19937 gen(rd());
  std::uniform_int_distribution<int> dist(0, 999999);
  int pin = dist(gen);
  char buf[7];
  std::snprintf(buf, sizeof(buf), "%06d", pin);
  return std::string(buf);
}

PairingResult Pairing::beginEphemeralPairing() {
  PairingResult r;
  r.success = true;
  r.displayToken = generatePin();
  return r;
}

bool Pairing::confirmPairing(const std::string& /*tokenFromPeer*/) {
  // Stub: accept any token for now.
  return true;
}

}  // namespace anyclick


