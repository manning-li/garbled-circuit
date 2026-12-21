#include "garbling/optimized/evaluator.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <vector>

#include "crypto/crypto_utils.h"
#include "utils/file_utils.h"

namespace optimized {

std::vector<Label> Evaluator::Evaluate(
    const std::vector<Label>& g_input_labels,
    const std::vector<Label>& e_input_labels,
    std::size_t g_party_id, std::size_t e_party_id) const {
  if (!garbled_circuit_loaded_) {
    throw std::runtime_error("File garbled_circuit.bin not loaded.");
  }

  const auto& circuit = static_cast<const GarbledCircuit&>(*garbled_circuit_);

  if (g_input_labels.size() != circuit.input_sizes[g_party_id] ||
      e_input_labels.size() != circuit.input_sizes[e_party_id]) {
    throw std::runtime_error("Invalid input labels.");
  }

  std::vector<std::optional<Label>> wires(circuit.num_wires);

  std::size_t g_wire_index = 0;
  for (std::size_t i = 0; i < g_party_id; ++i) {
    g_wire_index += circuit.input_sizes[i];
  }
  for (std::size_t i = 0; i < g_input_labels.size(); ++i) {
    wires[g_wire_index + i] = g_input_labels[i];
  }

  std::size_t e_wire_index = 0;
  for (std::size_t i = 0; i < e_party_id; ++i) {
    e_wire_index += circuit.input_sizes[i];
  }
  for (std::size_t i = 0; i < e_input_labels.size(); ++i) {
    wires[e_wire_index + i] = e_input_labels[i];
  }

  for (const auto& gate : circuit.gates) {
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

    Label output_label;
    switch (gate.type) {
      case GarbledGateType::kFreeXor:
        output_label = EvaluateFreeXorGate(input_labels);
        break;
      case GarbledGateType::kHalfGate:
        output_label = EvaluateHalfGate(gate, input_labels);
        break;
      case GarbledGateType::kGrr3:
      case GarbledGateType::kStandard:
        output_label = EvaluateGate(gate, input_labels, permutation_index);
        break;
    }

    wires[gate.output] = output_label;
  }

  // Output index range is based on Bristol Fashion.
  const std::size_t num_outputs = circuit.GetNumOutputs();
  const std::size_t num_wires = circuit.num_wires;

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

void Evaluator::LoadGates(std::ifstream& file, std::size_t num_gates) {
  auto& circuit = static_cast<GarbledCircuit&>(*garbled_circuit_);

  circuit.gates.reserve(num_gates);

  for (std::size_t i = 0; i < num_gates; ++i) {
    GarbledGate gate;

    gate.type = static_cast<GarbledGateType>(utils::ReadUint32(file));
    
    const std::size_t num_inputs = utils::ReadSize32(file);
    gate.inputs.resize(num_inputs);
    for (std::size_t& wire : gate.inputs) {
      wire = static_cast<std::size_t>(utils::ReadUint64(file));
    }

    gate.output = static_cast<std::size_t>(utils::ReadUint64(file));

    const std::size_t num_rows = utils::ReadSize32(file);
    gate.ciphertexts.resize(num_rows);

    for (auto& text : gate.ciphertexts) {
      file.read(reinterpret_cast<char*>(text.data()), text.size());
      if (!file) {
        throw std::runtime_error("Failed to read garbled row.");
      }
    }

    circuit.gates.push_back(std::move(gate));
  }
}

Label Evaluator::EvaluateGate(const GarbledGate& gate,
                              const std::vector<Label>& input_labels,
                              std::size_t permutation_index) const {
  const auto key = crypto::DeriveKey(input_labels);
  const bool is_grr3 = gate.type == GarbledGateType::kGrr3;

  if (is_grr3 && permutation_index == 0) {
    return crypto::Decrypt<Label, Ciphertext>(key, Ciphertext{});
  }

  const std::size_t index = is_grr3 ? permutation_index - 1 : permutation_index;
  return crypto::Decrypt<Label, Ciphertext>(key, gate.ciphertexts[index]);
}

Label Evaluator::EvaluateFreeXorGate(
    const std::vector<Label>& input_labels) const {
  if (input_labels.size() != 2) {
    throw std::runtime_error("Invalid num of gate inputs for free-xor.");
  }
  return crypto::XorLabels(input_labels[0], input_labels[1]);
}

Label Evaluator::EvaluateHalfGate(const GarbledGate& gate,
                                  const std::vector<Label>& input_labels) const
{
  if (input_labels.size() != 2) {
    throw std::runtime_error("Invalid num of gate inputs for half gate.");
  }

  const Label& input1 = input_labels[0];
  const Label& input2 = input_labels[1];

  const std::uint8_t p1 = input1[0] & 1;
  const std::uint8_t p2 = input2[0] & 1;

  const std::uint64_t g_tweak = 2 * static_cast<std::uint64_t>(gate.output);
  const std::uint64_t e_tweak = g_tweak + 1;

  const Label hash1 = crypto::Hash(input1, g_tweak);
  const Label hash2 = crypto::Hash(input2, e_tweak);

  const Label& g_ciphertext = gate.ciphertexts[0];
  const Label& e_ciphertext = gate.ciphertexts[1];

  // g_output = hash1 xor (p1 * g_ciphertext)
  Label g_output = hash1;
  if (p1) {
    g_output = crypto::XorLabels(g_output, g_ciphertext);
  }

  // e_output = hash2 xor (p2 * (e_ciphertext xor input1))
  Label e_output = hash2;
  if (p2) {
    Label mid_output = crypto::XorLabels(e_ciphertext, input1);
    e_output = crypto::XorLabels(e_output, mid_output);
  }

  return crypto::XorLabels(g_output, e_output);
}

}