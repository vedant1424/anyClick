#include "paired_store.h"
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;
namespace anyclick::paired {

static fs::path storePath() {
  const char* home = getenv("HOME");
  fs::path base = home ? home : ".";
  fs::path dir = base / ".anyclick";
  fs::create_directories(dir);
  return dir / "paired_pins.txt";
}

std::optional<std::string> loadPinForDevice(const std::string& deviceId) {
  std::ifstream in(storePath());
  if (!in) return std::nullopt;
  std::string id, pin;
  while (in >> id >> pin) {
    if (id == deviceId) return pin;
  }
  return std::nullopt;
}

bool savePinForDevice(const std::string& deviceId, const std::string& pin) {
  // naive append; no dedup for MVP
  std::ofstream out(storePath(), std::ios::app);
  if (!out) return false;
  out << deviceId << " " << pin << "\n";
  return true;
}

bool removePinForDevice(const std::string& deviceId) {
  std::ifstream in(storePath());
  if (!in) return false;
  std::vector<std::pair<std::string, std::string>> entries;
  std::string id, pin;
  while (in >> id >> pin) {
    if (id != deviceId) entries.emplace_back(id, pin);
  }
  std::ofstream out(storePath(), std::ios::trunc);
  if (!out) return false;
  for (auto& e : entries) out << e.first << " " << e.second << "\n";
  return true;
}

std::vector<std::pair<std::string, std::string>> listPins() {
  std::vector<std::pair<std::string, std::string>> entries;
  std::ifstream in(storePath());
  if (!in) return entries;
  std::string id, pin;
  while (in >> id >> pin) entries.emplace_back(id, pin);
  return entries;
}

static fs::path keyPath() {
  const char* home = getenv("HOME");
  fs::path base = home ? home : ".";
  fs::path dir = base / ".anyclick";
  fs::create_directories(dir);
  return dir / "paired_keys.txt";
}

std::optional<std::string> loadPeerKeyHexForDevice(const std::string& deviceId) {
  std::ifstream in(keyPath());
  if (!in) return std::nullopt;
  std::string id, hex;
  while (in >> id >> hex) {
    if (id == deviceId) return hex;
  }
  return std::nullopt;
}

bool savePeerKeyHexForDevice(const std::string& deviceId, const std::string& hex) {
  std::ofstream out(keyPath(), std::ios::app);
  if (!out) return false;
  out << deviceId << " " << hex << "\n";
  return true;
}

bool removePeerKeyHexForDevice(const std::string& deviceId) {
  std::ifstream in(keyPath());
  if (!in) return false;
  std::vector<std::pair<std::string, std::string>> entries;
  std::string id, hex;
  while (in >> id >> hex) {
    if (id != deviceId) entries.emplace_back(id, hex);
  }
  std::ofstream out(keyPath(), std::ios::trunc);
  if (!out) return false;
  for (auto& e : entries) out << e.first << " " << e.second << "\n";
  return true;
}

std::vector<std::pair<std::string, std::string>> listPeerKeys() {
  std::vector<std::pair<std::string, std::string>> entries;
  std::ifstream in(keyPath());
  if (!in) return entries;
  std::string id, hex;
  while (in >> id >> hex) entries.emplace_back(id, hex);
  return entries;
}

}  // namespace anyclick::paired


