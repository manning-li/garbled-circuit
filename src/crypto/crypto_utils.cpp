#include "crypto/crypto_utils.h"

#include <algorithm>

#include <openssl/kdf.h>
#include <openssl/rand.h>

namespace crypto {

constexpr char kInfo[] = "gc";
constexpr AesKey kFixedAesKeyForHalfGate{};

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

Label XorLabels(const Label& a, const Label& b) {
  Label result{};
  for (std::size_t i = 0; i < result.size(); ++i) {
    result[i] = a[i] ^ b[i];
  }
  return result;
}

// This implementation follows the construction in Zahur et al., "Two Halves 
// Make a Whole: Reducing Data Transfer in Garbled Circuits using Half Gates", 
// EUROCRYPT 2015.
//
// H(label, tweak) = AES_k(2 * label xor tweak) xor (2 * label xor tweak).
// 2 * label: transforms the original label in the finite field GF(2 ^ 128),
//            which is defined using the irreducible polynomial
//            p(x) = x^128 + x^7 + x^2 + x + 1.
// tweak: distinguishes different purposes.
// AES_k: is used as the permutation function。
// AES with a fixed key is used to instantiate the permutation.
Label Hash(const Label& label, std::uint64_t tweak) {
  Label input{};

  // Compute input = 2 * label.
  for (std::size_t i = 0; i < label.size(); ++i) {
    input[i] = static_cast<std::uint8_t>(label[i] << 1);  // Move bytes.
    if (i > 0) {
      input[i] |= label[i - 1] >> 7;
    }
  }

  // Reduce modulo p(x) if x^128 exists.
  if (label.back() & 0x80) {
    input[0] ^= 0x87;  // represents x^7 + x^2 + x + 1, derived from p(x).
  }

  // Compute input = input (128 bits) xor (0^64 || tweak (64 bits)).
  for (std::size_t i = 0; i < sizeof(tweak); ++i) {
    input[i] ^= static_cast<std::uint8_t>(tweak & 0xFF);
    tweak >>= 8;
  }

  const Label encrypted = Encrypt<Label, Label>(kFixedAesKeyForHalfGate, input);
  return XorLabels(encrypted, input);
}

}