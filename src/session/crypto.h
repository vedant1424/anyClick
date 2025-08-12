#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace anyclick::crypto {

struct KeyPair {
  std::vector<std::uint8_t> publicKey;  // 32 bytes
  std::vector<std::uint8_t> privateKey; // 32 bytes
};

struct CryptoContext {
  std::vector<std::uint8_t> aesKey; // 32 bytes
  bool established = false;
};

KeyPair generateX25519KeyPair();
std::vector<std::uint8_t> computeSharedSecret(const std::vector<std::uint8_t>& myPrivate,
                                              const std::vector<std::uint8_t>& theirPublic);
std::vector<std::uint8_t> hkdfSha256(const std::vector<std::uint8_t>& input,
                                     const std::vector<std::uint8_t>& salt,
                                     std::size_t outLen);

bool aesGcmEncrypt(const std::vector<std::uint8_t>& key,
                   const std::vector<std::uint8_t>& plaintext,
                   std::vector<std::uint8_t>& outNonce12,
                   std::vector<std::uint8_t>& outCiphertextWithTag);

bool aesGcmDecrypt(const std::vector<std::uint8_t>& key,
                   const std::vector<std::uint8_t>& nonce12,
                   const std::vector<std::uint8_t>& ciphertextWithTag,
                   std::vector<std::uint8_t>& outPlaintext);

}  // namespace anyclick::crypto


