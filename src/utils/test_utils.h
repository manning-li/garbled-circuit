#ifndef TEST_UTILS_H
#define TEST_UTILS_H

#include <cstddef>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

namespace utils {

std::vector<std::string> ParseFields(std::istringstream& line);

std::vector<std::uint8_t> HexToBits(const std::string& hex,
                                    std::size_t expected_size);
std::string BitsToHex(const std::vector<std::uint8_t>& bits);

}  // namespace utils

#endif
