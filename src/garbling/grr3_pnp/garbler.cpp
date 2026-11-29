#include "garbling/grr3_pnp/garbler.h"

#include <algorithm>
#include <cstddef>
#include <utility>

#include "circuit/evaluator.h"
#include "crypto/crypto_utils.h"
#include "utils/file_utils.h"

namespace grr3_pnp {

namespace {

std::size_t GetNumCiphertexts(circuit::GateType type) {
  switch (type) {
    case circuit::GateType::EQ:
    case circuit::GateType::ERR:
      return 0;

    case circuit::GateType::INV:
    case circuit::GateType::NOT:
    case circuit::GateType::EQW:
      return 2;

    case circuit::GateType::AND:
    case circuit::GateType::NAND:
    case circuit::GateType::NOR:
    case circuit::GateType::OR:
    case circuit::GateType::XNOR:
    case circuit::GateType::XOR:
      return 3;
  }
  return 0;
}

}  // namespace

void Garbler::GarbleCircuit(const circuit::Circuit& circuit) {

  // initialized.

  wire_labels_.resize(circuit.num_wires);
  for (std::size_t i = 0; i < circuit.GetNumInputs(); ++i) {
    wire_labels_[i] = GenerateWireLabels();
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
    const std::size_t num_combinations = 
        gate.type == circuit::GateType::EQ ? 0 : (1U << num_inputs);  // 2^n

    const std::size_t num_ciphertexts = GetNumCiphertexts(gate.type);
    garbled_gate.ciphertexts.resize(num_ciphertexts);

    if (num_inputs != 2) {
      wire_labels_[gate.output] = GenerateWireLabels();
    }

    // Assume that GRR3 always omits the first row (permutation index 0)
    // for two-input gates.

    // TODO: Support EQ gate.
    for (std::size_t permutation_index = 0;
         permutation_index < num_combinations; ++permutation_index) {
      
      std::vector<std::uint8_t> input_values;
      std::vector<Label> input_labels;

      for (std::size_t i = 0; i < num_inputs; ++i) {
        const std::uint8_t permutation_bit =
            static_cast<std::uint8_t>((permutation_index >> i) & 1);

        const std::size_t wire_index = garbled_gate.inputs[i];
        const WireLabels& labels = wire_labels_[wire_index];

        const std::uint8_t zero_label_permutation_bit = labels.zero[0] & 1;
        const std::uint8_t input_value =
            permutation_bit == zero_label_permutation_bit ? 0 : 1;

        input_values.push_back(input_value);
        input_labels.push_back(input_value == 0 ? labels.zero : labels.one);
      }

      const std::uint8_t output_value =
          circuit::EvaluateGate(gate, input_values);
      const auto key = crypto::DeriveKey(input_labels);

      if (num_inputs == 2 && permutation_index == 0) {
        wire_labels_[gate.output] = 
            GenerateWireLabelsFromKey(key, output_value);
        continue;  // Omits the first row.
      }

      const Label& output_label = 
          output_value == 0
              ? wire_labels_[gate.output].zero
              : wire_labels_[gate.output].one;
      
      Plaintext plaintext{};
      std::copy(output_label.begin(), output_label.end(), plaintext.begin());
      const Ciphertext encrypted =
          crypto::Encrypt<Plaintext, Ciphertext>(key, plaintext);

      const std::size_t ciphertext_index =
          num_inputs == 2 ? permutation_index - 1 : permutation_index;
      garbled_gate.ciphertexts[ciphertext_index] = encrypted;
    }
    garbled_circuit.gates.push_back(std::move(garbled_gate));
  }
}

WireLabels Garbler::GenerateWireLabels() {
  WireLabels labels;

  labels.zero = crypto::GenerateLabel();
  labels.one = crypto::GenerateLabel();

  const std::uint8_t one_label_permutation_bit = (labels.zero[0] & 1) ^ 1;
  labels.one[0] = (labels.one[0] & ~1) | one_label_permutation_bit;

  return labels;
}

WireLabels Garbler::GenerateWireLabelsFromKey(
    const AesKey& key, std::uint8_t output_value) {

  const Label output_label =
      crypto::Decrypt<Label, Ciphertext>(key, Ciphertext{});
  
  WireLabels labels;

  if (output_value == 0) {
    labels.zero = output_label;
    labels.one = crypto::GenerateLabel();

    const std::uint8_t one_label_permutation_bit = (labels.zero[0] & 1) ^ 1;
    labels.one[0] = (labels.one[0] & ~1) | one_label_permutation_bit;
  } else {
    labels.one = output_label;
    labels.zero = crypto::GenerateLabel();

    const std::uint8_t zero_label_permutation_bit = (labels.one[0] & 1) ^ 1;
    labels.zero[0] = (labels.zero[0] & ~1) | zero_label_permutation_bit;
  }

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

}  // namespace grr3_pnp