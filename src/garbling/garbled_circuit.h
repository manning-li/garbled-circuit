#ifndef GARBLING_GARBLED_CIRCUIT_H
#define GARBLING_GARBLED_CIRCUIT_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <vector>

#include "type.h"

namespace garbling {

template <typename CiphertextType>
struct GarbledGate {
  std::vector<std::size_t> inputs;  // Input wire indices, except for
                                    // EQ gate: inputs[0] is constant value.
  std::size_t output;
  std::vector<CiphertextType> ciphertexts;
};

template <typename CiphertextType>
struct GarbledCircuit {
  std::size_t num_gates;
  std::size_t num_wires;
  std::vector<std::size_t> input_sizes;
  std::vector<std::size_t> output_sizes;

  std::vector<GarbledGate<CiphertextType>> gates;

  std::size_t GetNumInputs() const {
    return std::accumulate(
        input_sizes.begin(), input_sizes.end(), std::size_t{0});
  }

  std::size_t GetNumOutputs() const {
    return std::accumulate(
        output_sizes.begin(), output_sizes.end(), std::size_t{0});
  }
};

}  // namespace garbling

#endif  // GARBLING_GARBLED_CIRCUIT_H
