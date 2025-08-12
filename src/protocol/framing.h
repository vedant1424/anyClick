#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace anyclick::framing {

// TCP framing: 4-byte big-endian length prefix + payload
inline std::vector<std::uint8_t> frameTcp(const std::string& payload) {
  std::vector<std::uint8_t> out(4 + payload.size());
  std::uint32_t len = static_cast<std::uint32_t>(payload.size());
  out[0] = static_cast<std::uint8_t>((len >> 24) & 0xFF);
  out[1] = static_cast<std::uint8_t>((len >> 16) & 0xFF);
  out[2] = static_cast<std::uint8_t>((len >> 8) & 0xFF);
  out[3] = static_cast<std::uint8_t>(len & 0xFF);
  std::memcpy(out.data() + 4, payload.data(), payload.size());
  return out;
}

inline bool parseTcp(const std::vector<std::uint8_t>& in, std::size_t& offset, std::string& outPayload) {
  if (in.size() - offset < 4) return false;
  std::uint32_t len = (static_cast<std::uint32_t>(in[offset]) << 24) |
                      (static_cast<std::uint32_t>(in[offset + 1]) << 16) |
                      (static_cast<std::uint32_t>(in[offset + 2]) << 8) |
                      (static_cast<std::uint32_t>(in[offset + 3]));
  if (in.size() - offset < 4 + len) return false;
  outPayload.assign(reinterpret_cast<const char*>(in.data() + offset + 4), len);
  offset += 4 + len;
  return true;
}

// UDP micro-framing
struct UdpHeader {
  std::uint16_t magic;  // 0xACAC
  std::uint8_t version; // 1
  std::uint8_t type;    // 1=mouse, etc
  std::uint64_t seq;    // network order when serialized
};

inline std::vector<std::uint8_t> frameUdp(std::uint8_t type, std::uint64_t seq, const std::string& payload) {
  std::vector<std::uint8_t> out;
  out.reserve(12 + payload.size());
  out.push_back(0xAC); out.push_back(0xAC);
  out.push_back(0x01);
  out.push_back(type);
  for (int i = 7; i >= 0; --i) out.push_back(static_cast<std::uint8_t>((seq >> (i*8)) & 0xFF));
  out.insert(out.end(), payload.begin(), payload.end());
  return out;
}

}  // namespace anyclick::framing


