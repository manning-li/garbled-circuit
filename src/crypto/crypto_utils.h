#ifndef CRYPTO_UTILS_H
#define CRYPTO_UTILS_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <vector>

#include <openssl/evp.h>

#include "type.h"

namespace crypto {

AesKey DeriveKey(const std::vector<Label>& input_labels);

Label GenerateLabel();

template <typename PlaintextType, typename CiphertextType>
CiphertextType Encrypt(const AesKey& key, const PlaintextType& plaintext) {

  CiphertextType ciphertext{};

  std::unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)> context(
      EVP_CIPHER_CTX_new(), EVP_CIPHER_CTX_free);
  if (context == nullptr) {
    throw std::runtime_error("Failed to create AES context.");
  }

  int output_size = 0;
  int final_size = 0;

  if (EVP_EncryptInit_ex(
          context.get(), EVP_aes_256_ecb(), nullptr, key.data(), nullptr) <= 0 ||
      EVP_CIPHER_CTX_set_padding(context.get(), 0) <= 0 ||
      EVP_EncryptUpdate(
          context.get(), ciphertext.data(), &output_size, plaintext.data(),
          static_cast<int>(plaintext.size())) <= 0 ||
      EVP_EncryptFinal_ex(
          context.get(), ciphertext.data() + output_size, &final_size) <= 0 ||
      static_cast<std::size_t>(output_size + final_size) != ciphertext.size()) {
    throw std::runtime_error("Failed to encrypt.");
  }

  return ciphertext;
}

template <typename PlaintextType, typename CiphertextType>
PlaintextType Decrypt(const AesKey& key, const CiphertextType& ciphertext) {
  
  PlaintextType plaintext{};

  std::unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)> context(
      EVP_CIPHER_CTX_new(), EVP_CIPHER_CTX_free);
  if (context == nullptr) {
    throw std::runtime_error("Failed to create AES context.");
  }

  int output_size = 0;
  int final_size = 0;

  if (EVP_DecryptInit_ex(
          context.get(), EVP_aes_256_ecb(), nullptr, key.data(), nullptr) <= 0 ||
      EVP_CIPHER_CTX_set_padding(context.get(), 0) <= 0 ||
      EVP_DecryptUpdate(
          context.get(), plaintext.data(), &output_size, ciphertext.data(),
          static_cast<int>(ciphertext.size())) <= 0 ||
      EVP_DecryptFinal_ex(
          context.get(), plaintext.data() + output_size, &final_size) <= 0 ||
      static_cast<std::size_t>(output_size + final_size) != plaintext.size()) {
    throw std::runtime_error("Failed to decrypt.");
  }

  return plaintext;
}

Label XorLabels(const Label& a, const Label& b);
Label Hash(const Label& label, std::uint64_t tweak);

}  // namespace crypto

#endif // CRYPTO_UTILS_H