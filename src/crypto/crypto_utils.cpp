#include "crypto/crypto_utils.h"

#include <algorithm>

#include <openssl/kdf.h>
#include <openssl/rand.h>

namespace crypto {

constexpr char kInfo[] = "gc";

AesKey DeriveKey(const std::vector<Label>& input_labels) {
  std::vector<std::uint8_t> material;

  for (const Label& label : input_labels) {
    material.insert(material.end(), label.begin(), label.end());
  }

  // TODO: Support EQ gate.
  if (material.empty()) {
    throw std::runtime_error("Invalid input labels.");
  }

  std::array<std::uint8_t, kAesKeySize> key{};

  // Using HKDF-SHA256.

  std::unique_ptr<EVP_PKEY_CTX, decltype(&EVP_PKEY_CTX_free)> context(
    EVP_PKEY_CTX_new_id(EVP_PKEY_HKDF, nullptr), EVP_PKEY_CTX_free);
  if (context == nullptr) {
    throw std::runtime_error("Failed to create HKDF context.");
  }

  if (EVP_PKEY_derive_init(context.get()) <= 0 ||
      EVP_PKEY_CTX_set_hkdf_md(context.get(), EVP_sha256()) <= 0 ||
      EVP_PKEY_CTX_set1_hkdf_key(
          context.get(), material.data(),
          static_cast<int>(material.size())) <= 0) {
    throw std::runtime_error("Failed to set HKDF config.");
  }

  if (EVP_PKEY_CTX_add1_hkdf_info(
          context.get(), reinterpret_cast<const unsigned char*>(kInfo),
          static_cast<int>(sizeof(kInfo) - 1)) <= 0) {
    throw std::runtime_error("Failed to set HKDF info.");
  }

  std::size_t key_size = key.size();
  if (EVP_PKEY_derive(context.get(), key.data(), &key_size) <= 0 ||
      key_size != key.size()) {
    throw std::runtime_error("Failed to derive key.");
  }

  return key;
}

Label GenerateLabel() {
  Label label{};

  if (RAND_bytes(
          reinterpret_cast<unsigned char*>(label.data()),
          static_cast<int>(label.size())) != 1) {
    throw std::runtime_error("Failed to generate label.");
  }

  return label;
}

}