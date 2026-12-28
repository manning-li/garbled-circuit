#include "utils/test_utils.h"

#include <algorithm>
#include <sstream>
#include <stdexcept>

namespace utils {

namespace {

uint8_t HexToDecimal(char c) {
  if (c >= '0' && c <= '9') return static_cast<std::uint8_t>(c - '0');
  if (c >= 'a' && c <= 'f') return static_cast<std::uint8_t>(c - 'a' + 10);
  if (c >= 'A' && c <= 'F') return static_cast<std::uint8_t>(c - 'A' + 10);

  throw std::runtime_error("Invalid hexadecimal character.");
}

char DecimalToHex(std::uint8_t value) {
  if (value < 10) return static_cast<char>('0' + value);
  if (value < 16) return static_cast<char>('a' + value - 10);

  throw std::runtime_error("Invalid decimal value.");
}

}  // namespace

std::vector<std::string> ParseFields(std::istringstream& line) {
  std::vector<std::string> fields;
  std::string field;
  while (std::getline(line, field, ',')) {
    fields.push_back(field);
  }
  return fields;
}

std::vector<std::uint8_t> HexToBits(const std::string& hex,
                                std::size_t expected_size) {
  std::vector<std::uint8_t> bits;

  for (auto it = hex.rbegin(); it != hex.rend(); ++it) {
    const std::uint8_t value = HexToDecimal(*it);
    for (int i = 0; i <= 3; ++i) {
      bits.push_back((value >> i) & 1);
    }
  }

  if (bits.size() < expected_size) {
    bits.resize(expected_size, 0);
  } else if (bits.size() > expected_size) {
    bits.resize(expected_size);
  }

  return bits;
}

std::string BitsToHex(const std::vector<std::uint8_t>& bits) {
  std::string hex;

  const std::size_t padding_size = (4 - bits.size() % 4) % 4;
  std::vector<std::uint8_t> padded_bits(bits);
  padded_bits.resize(bits.size() + padding_size, 0);

  for (std::size_t i = 0; i < padded_bits.size(); i += 4) {
    std::uint8_t value = 0;
    for (std::size_t j = 0; j < 4; ++j) {
      if (padded_bits[i + j] == 1) {
        value += (1 << j);
      }
    }
    hex.push_back(DecimalToHex(value));
  }
  
  std::reverse(hex.begin(), hex.end());
  return hex;
}

}  // namespace utils
