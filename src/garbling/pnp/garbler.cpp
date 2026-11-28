#include "garbling/pnp/garbler.h"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>

#include "circuit/evaluator.h"
#include "crypto/crypto_utils.h"
#include "utils/file_utils.h"

namespace pnp {

void Garbler::GarbleCircuit(const circuit::Circuit& circuit) {

  // initialized.

  wire_labels_.clear();
  wire_labels_.reserve(circuit.num_wires);
  for (std::size_t i = 0; i < circuit.num_wires; ++i) {
    wire_labels_.push_back(GenerateWireLabels());
  }

  auto& garbled_circuit = static_cast<GarbledCircuit&>(*garbled_circuit_);
  garbled_circuit = GarbledCircuit{};
  garbled_circuit.num_gates = circuit.num_gates;
  garbled_circuit.num_wires = circuit.num_wires;
  garbled_circuit.input_sizes = circuit.input_sizes;
  garbled_circuit.output_sizes = circuit.output_sizes;
  garbled_circuit.gates.reserve(circuit.num_gates);

  // Iterate gates and generate its garbled table (ciphertexts).

  for (const auto& gate : circuit.gates) {
    GarbledGate garbled_gate;
    garbled_gate.inputs = gate.inputs;
    garbled_gate.output = gate.output;

    const std::size_t num_inputs = garbled_gate.inputs.size();
    const std::size_t num_rows = 
        gate.type == circuit::GateType::EQ ? 0 : (1U << num_inputs);  // 2^n
    
    garbled_gate.ciphertexts.resize(num_rows);

    // TODO: Support EQ gate.
    for (std::size_t row_index = 0; row_index < num_rows; ++row_index) {
      std::vector<std::uint8_t> input_values;
      std::vector<Label> input_labels;
      std::size_t permutation_index = 0;

      for (std::size_t i = 0; i < num_inputs; ++i) {
        const std::uint8_t bit =
            static_cast<std::uint8_t>((row_index >> i) & 1);

        input_values.push_back(bit);
        const std::size_t wire_index = garbled_gate.inputs[i];
        const WireLabels& labels = wire_labels_[wire_index];
        input_labels.push_back(bit == 0 ? labels.zero : labels.one);

        const std::uint8_t permutation_bit = input_labels.back()[0] & 1;
        permutation_index |=
            static_cast<std::size_t>(permutation_bit) << i;
      }

      const std::uint8_t output_value = 
          circuit::EvaluateGate(gate, input_values);
      const Label& output_label = 
          output_value == 0
              ? wire_labels_[gate.output].zero
              : wire_labels_[gate.output].one;

      const auto key = crypto::DeriveKey(input_labels);

      Plaintext plaintext{};  // Init with 0.
      std::copy(output_label.begin(), output_label.end(), plaintext.begin());
      const Ciphertext encrypted =
          crypto::Encrypt<Plaintext, Ciphertext>(key, plaintext);

      garbled_gate.ciphertexts[permutation_index] = encrypted;
    }
    garbled_circuit.gates.push_back(std::move(garbled_gate));
  }
}

WireLabels Garbler::GenerateWireLabels() {
  WireLabels labels;

  labels.zero = crypto::GenerateLabel();
  labels.one = crypto::GenerateLabel();

  // TODO:
  std::uint8_t permutation_bit = labels.zero[0] & 1;
  permutation_bit = 1 - permutation_bit;
  labels.one[0] = labels.one[0] & ~1;
  labels.one[0] = labels.one[0] | permutation_bit;

  return labels;
}

void Garbler::SaveGates(std::ofstream& file) const {
  const auto& circuit = static_cast<const GarbledCircuit&>(*garbled_circuit_);

  for (const auto& gate : circuit.gates) {
    utils::WriteSize32(file, gate.inputs.size());
    for (std::size_t wire : gate.inputs) {
      utils::WriteUint64(file, wire);
    }
    utils::WriteUint64(file, gate.output);
    utils::WriteSize32(file, gate.ciphertexts.size());
    for (const auto& text : gate.ciphertexts) {
      file.write(reinterpret_cast<const char*>(text.data()), text.size());
    }
  }
}

}  // namespace pnp