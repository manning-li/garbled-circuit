#ifndef TYPE_H
#define TYPE_H

#include <array>
#include <cstddef>
#include <cstdint>

// Label.
constexpr std::size_t kLabelSize = 16;
using Label = std::array<std::uint8_t, kLabelSize>;

// AES.
constexpr std::size_t kAesKeySize = 32;
constexpr std::size_t kBlockSize = 16;

using AesKey = std::array<std::uint8_t, kAesKeySize>;
using CheckValue = std::array<std::uint8_t, kBlockSize>;

// Plaintext and ciphertext.
constexpr std::size_t kPlaintext16Size = kBlockSize;
constexpr std::size_t kPlaintext32Size = 2 * kBlockSize;

constexpr std::size_t kCiphertext16Size = kBlockSize;
constexpr std::size_t kCiphertext32Size = 2 * kBlockSize;

using Plaintext16 = std::array<std::uint8_t, kPlaintext16Size>;
using Plaintext32 = std::array<std::uint8_t, kPlaintext32Size>;

using Ciphertext16 = std::array<std::uint8_t, kCiphertext16Size>;
using Ciphertext32 = std::array<std::uint8_t, kCiphertext32Size>;

// Wire labels.
struct WireLabels {
  Label zero;
  Label one;
};

#endif  // TYPE_H