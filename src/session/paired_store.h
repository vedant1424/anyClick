#pragma once
#include <optional>
#include <string>
#include <vector>

namespace anyclick::paired {

std::optional<std::string> loadPinForDevice(const std::string& deviceId);
bool savePinForDevice(const std::string& deviceId, const std::string& pin);
bool removePinForDevice(const std::string& deviceId);
std::vector<std::pair<std::string, std::string>> listPins();

// Trust-on-first-use storage of peer public key (hex-encoded)
std::optional<std::string> loadPeerKeyHexForDevice(const std::string& deviceId);
bool savePeerKeyHexForDevice(const std::string& deviceId, const std::string& hex);
bool removePeerKeyHexForDevice(const std::string& deviceId);
std::vector<std::pair<std::string, std::string>> listPeerKeys();

}  // namespace anyclick::paired


