#include "crypto.h"
#include <openssl/evp.h>
#include <openssl/kdf.h>
#include <openssl/rand.h>
#include <cstring>

namespace anyclick::crypto {

KeyPair generateX25519KeyPair() {
  KeyPair kp;
  EVP_PKEY_CTX* pctx = EVP_PKEY_CTX_new_id(EVP_PKEY_X25519, nullptr);
  EVP_PKEY* pkey = nullptr;
  EVP_PKEY_keygen_init(pctx);
  EVP_PKEY_keygen(pctx, &pkey);
  size_t pubLen = 0, privLen = 0;
  EVP_PKEY_get_raw_public_key(pkey, nullptr, &pubLen);
  EVP_PKEY_get_raw_private_key(pkey, nullptr, &privLen);
  kp.publicKey.resize(pubLen); kp.privateKey.resize(privLen);
  EVP_PKEY_get_raw_public_key(pkey, kp.publicKey.data(), &pubLen);
  EVP_PKEY_get_raw_private_key(pkey, kp.privateKey.data(), &privLen);
  EVP_PKEY_free(pkey);
  EVP_PKEY_CTX_free(pctx);
  return kp;
}

std::vector<std::uint8_t> computeSharedSecret(const std::vector<std::uint8_t>& myPrivate,
                                              const std::vector<std::uint8_t>& theirPublic) {
  std::vector<std::uint8_t> secret(32);
  EVP_PKEY* my = EVP_PKEY_new_raw_private_key(EVP_PKEY_X25519, nullptr, myPrivate.data(), myPrivate.size());
  EVP_PKEY* peer = EVP_PKEY_new_raw_public_key(EVP_PKEY_X25519, nullptr, theirPublic.data(), theirPublic.size());
  EVP_PKEY_CTX* ctx = EVP_PKEY_CTX_new(my, nullptr);
  EVP_PKEY_derive_init(ctx);
  EVP_PKEY_derive_set_peer(ctx, peer);
  size_t outLen = secret.size();
  EVP_PKEY_derive(ctx, secret.data(), &outLen);
  secret.resize(outLen);
  EVP_PKEY_CTX_free(ctx); EVP_PKEY_free(my); EVP_PKEY_free(peer);
  return secret;
}

std::vector<std::uint8_t> hkdfSha256(const std::vector<std::uint8_t>& input,
                                     const std::vector<std::uint8_t>& salt,
                                     std::size_t outLen) {
  std::vector<std::uint8_t> out(outLen);
  EVP_PKEY_CTX* pctx = EVP_PKEY_CTX_new_id(EVP_PKEY_HKDF, nullptr);
  EVP_PKEY_derive_init(pctx);
  EVP_PKEY_CTX_set_hkdf_md(pctx, EVP_sha256());
  EVP_PKEY_CTX_set1_hkdf_salt(pctx, salt.data(), salt.size());
  EVP_PKEY_CTX_set1_hkdf_key(pctx, input.data(), input.size());
  const unsigned char info[] = {'a','n','y','c','l','i','c','k'};
  EVP_PKEY_CTX_add1_hkdf_info(pctx, info, sizeof(info));
  size_t len = out.size();
  EVP_PKEY_derive(pctx, out.data(), &len);
  out.resize(len);
  EVP_PKEY_CTX_free(pctx);
  return out;
}

bool aesGcmEncrypt(const std::vector<std::uint8_t>& key,
                   const std::vector<std::uint8_t>& plaintext,
                   std::vector<std::uint8_t>& outNonce12,
                   std::vector<std::uint8_t>& outCiphertextWithTag) {
  outNonce12.resize(12);
  RAND_bytes(outNonce12.data(), outNonce12.size());
  EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
  EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, nullptr, nullptr);
  EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, outNonce12.size(), nullptr);
  EVP_EncryptInit_ex(ctx, nullptr, nullptr, key.data(), outNonce12.data());
  outCiphertextWithTag.resize(plaintext.size() + 16);
  int outl1 = 0, outl2 = 0;
  EVP_EncryptUpdate(ctx, outCiphertextWithTag.data(), &outl1, plaintext.data(), plaintext.size());
  EVP_EncryptFinal_ex(ctx, outCiphertextWithTag.data() + outl1, &outl2);
  int tagLen = 16;
  EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, tagLen, outCiphertextWithTag.data() + outl1 + outl2);
  outCiphertextWithTag.resize(outl1 + outl2 + tagLen);
  EVP_CIPHER_CTX_free(ctx);
  return true;
}

bool aesGcmDecrypt(const std::vector<std::uint8_t>& key,
                   const std::vector<std::uint8_t>& nonce12,
                   const std::vector<std::uint8_t>& ciphertextWithTag,
                   std::vector<std::uint8_t>& outPlaintext) {
  if (ciphertextWithTag.size() < 16) return false;
  std::size_t csz = ciphertextWithTag.size() - 16;
  const unsigned char* tag = ciphertextWithTag.data() + csz;
  EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
  EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, nullptr, nullptr);
  EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, nonce12.size(), nullptr);
  EVP_DecryptInit_ex(ctx, nullptr, nullptr, key.data(), nonce12.data());
  outPlaintext.resize(csz);
  int outl1 = 0, outl2 = 0;
  EVP_DecryptUpdate(ctx, outPlaintext.data(), &outl1, ciphertextWithTag.data(), csz);
  EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, 16, const_cast<unsigned char*>(tag));
  int ok = EVP_DecryptFinal_ex(ctx, outPlaintext.data() + outl1, &outl2);
  EVP_CIPHER_CTX_free(ctx);
  if (ok <= 0) return false;
  outPlaintext.resize(outl1 + outl2);
  return true;
}

}  // namespace anyclick::crypto


