#include "garbling/pnp/evaluator.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <vector>

#include "crypto/crypto_utils.h"

namespace pnp {

std::vector<Label> Evaluator::Evaluate(
    const std::vector<Label>& g_input_labels,
    const std::vector<Label>& e_input_labels,
    std::size_t g_party_id, std::size_t e_party_id) const {
  if (!garbled_circuit_loaded_) {
    throw std::runtime_error("File garbled_circuit.bin not loaded.");
  }

  if (g_input_labels.size() != garbled_circuit_.input_sizes[g_party_id] ||
      e_input_labels.size() != garbled_circuit_.input_sizes[e_party_id]) {
    throw std::runtime_error("Invalid input labels.");
  }

  std::vector<std::optional<Label>> wires(garbled_circuit_.num_wires);

  std::size_t g_wire_index = 0;
  for (std::size_t i = 0; i < g_party_id; ++i) {
    g_wire_index += garbled_circuit_.input_sizes[i];
  }
  for (std::size_t i = 0; i < g_input_labels.size(); ++i) {
    wires[g_wire_index + i] = g_input_labels[i];
  }

  std::size_t e_wire_index = 0;
  for (std::size_t i = 0; i < e_party_id; ++i) {
    e_wire_index += garbled_circuit_.input_sizes[i];
  }
  for (std::size_t i = 0; i < e_input_labels.size(); ++i) {
    wires[e_wire_index + i] = e_input_labels[i];
  }

  for (const auto& gate : garbled_circuit_.gates) {
    std::vector<Label> input_labels;
    std::size_t permutation_index = 0;

    for (std::size_t i = 0; i < gate.inputs.size(); ++i) {
      const std::size_t wire_index = gate.inputs[i];
      
      if (!wires[wire_index].has_value()) {
        throw std::runtime_error(
            "Input wire not assigned: wires[" + std::to_string(wire_index) 
            + "].");
      }
      input_labels.push_back(*wires[wire_index]);

      const std::uint8_t permutation_bit = input_labels.back()[0] & 1;
      permutation_index |=
          static_cast<std::size_t>(permutation_bit) << i;
    }

    const auto key = crypto::DeriveKey(input_labels);
    const Plaintext output_label =
        crypto::Decrypt<Plaintext, Ciphertext>(
            key, gate.ciphertexts[permutation_index]);
    wires[gate.output] = output_label;
  }

  // Output index range is based on Bristol Fashion.
  const std::size_t num_outputs = garbled_circuit_.GetNumOutputs();
  const std::size_t num_wires = garbled_circuit_.num_wires;

  std::vector<Label> output_labels;
  for (std::size_t i = (num_wires - num_outputs); i < num_wires; ++i) {
    if (!wires[i].has_value()) {
      throw std::runtime_error(
          "Output wire not assigned: wires[" + std::to_string(i) + "].");
    }
    output_labels.push_back(*wires[i]);
  }

  return output_labels;
}

}