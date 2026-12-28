#include "garbling/optimized/garbler.h"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>

#include "circuit/evaluator.h"
#include "crypto/crypto_utils.h"
#include "utils/file_utils.h"

namespace optimized {

namespace {

std::size_t GetNumCiphertexts(circuit::GateType type, Mode mode) {
  if (IsHalfGate(type, mode)) {
    return 2;
  }
  if (IsFreeXorGate(type, mode)) {
    return 0;
  }
  if (IsGrr3Gate(type, mode)) {
    return 3;
  }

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
      return 4;
  }
  return 0;
}

}  // namespace

Garbler::Garbler(Mode mode) : mode_(mode) {
  garbled_circuit_ = std::make_unique<GarbledCircuit>();
  if (UseFreeXor(mode_)) {
    delta_ = crypto::GenerateLabel();
    delta_[0] |= 1;
  }
}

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

    if (IsFreeXorGate(gate.type, mode_)) {
      garbled_gate.type = GarbledGateType::kFreeXor;
      GarbleFreeXorGate(gate);
    } else if (IsHalfGate(gate.type, mode_)) {
      garbled_gate.type = GarbledGateType::kHalfGate;
      GarbleHalfGate(gate, garbled_gate);
    } else {
      garbled_gate.type = GarbledGateType::kStandard;
      GarbleGate(gate, garbled_gate);
    }

    garbled_circuit.gates.push_back(std::move(garbled_gate));
  }
}

void Garbler::GarbleGate(const circuit::Gate& gate, GarbledGate& garbled_gate) {
  const std::size_t num_inputs = gate.inputs.size();
  const std::size_t num_combinations =
      gate.type == circuit::GateType::EQ ? 0 : (1U << num_inputs);
  const std::size_t num_ciphertexts = GetNumCiphertexts(gate.type, mode_);

  garbled_gate.ciphertexts.resize(num_ciphertexts);

  bool is_grr3 = IsGrr3Gate(gate.type, mode_);
  garbled_gate.type = is_grr3 ? GarbledGateType::kGrr3
                              : GarbledGateType::kStandard;
  
  // Generate output labels for non grr3 gates.
  if (!is_grr3) {
    wire_labels_[gate.output] = GenerateWireLabels();
  }

  for (std::size_t permutation_index = 0;
       permutation_index < num_combinations;
       ++permutation_index) {

    std::vector<std::uint8_t> input_values;
    std::vector<Label> input_labels;

    for (std::size_t i = 0; i < num_inputs; ++i) {
      const std::uint8_t permutation_bit =
          static_cast<std::uint8_t>((permutation_index >> i) & 1);
      const WireLabels& labels = wire_labels_[gate.inputs[i]];
      const std::uint8_t zero_label_permutation_bit = labels.zero[0] & 1;
      const std::uint8_t input_value =
          permutation_bit == zero_label_permutation_bit ? 0 : 1;

      input_values.push_back(input_value);
      input_labels.push_back(input_value == 0 ? labels.zero : labels.one);
    }

    const std::uint8_t output_value = circuit::EvaluateGate(gate, input_values);
    const auto key = crypto::DeriveKey(input_labels);

    // Omit the first row when applying grr3.
    if (is_grr3 && permutation_index == 0) {
      wire_labels_[gate.output] = GenerateWireLabels(key, output_value);
      continue;
    }

    const Label& output_label =
        output_value == 0 ? wire_labels_[gate.output].zero
                          : wire_labels_[gate.output].one;

    Plaintext plaintext{};
    std::copy(output_label.begin(), output_label.end(), plaintext.begin());

    const Ciphertext encrypted =
        crypto::Encrypt<Plaintext, Ciphertext>(key, plaintext);

    const std::size_t ciphertext_index =
        is_grr3 ? permutation_index - 1 : permutation_index;

    garbled_gate.ciphertexts[ciphertext_index] = encrypted;
  }
}

void Garbler::GarbleFreeXorGate(const circuit::Gate& gate) {
  const WireLabels& input1 = wire_labels_[gate.inputs[0]];
  const WireLabels& input2 = wire_labels_[gate.inputs[1]];

  WireLabels& output = wire_labels_[gate.output];
  output.zero =  crypto::XorLabels(input1.zero, input2.zero);
  output.one = crypto::XorLabels(output.zero, delta_);

  if (gate.type == circuit::GateType::XNOR) {
    std::swap(output.zero, output.one);
  }
}

void Garbler::GarbleHalfGate(const circuit::Gate& gate,
                             GarbledGate& garbled_gate) {
  const WireLabels& input1 = wire_labels_[gate.inputs[0]];
  const WireLabels& input2 = wire_labels_[gate.inputs[1]];
  WireLabels& output = wire_labels_[gate.output];

  const std::uint8_t p1 = input1.zero[0] & 1;
  const std::uint8_t p2 = input2.zero[0] & 1;

  // Assign unique tweaks to each Half-Gate.
  const std::uint64_t g_tweak = 2 * static_cast<std::uint64_t>(gate.output);
  const std::uint64_t e_tweak = g_tweak + 1;

  const Label hash1_zero = crypto::Hash(input1.zero, g_tweak);
  const Label hash1_one = crypto::Hash(input1.one, g_tweak);
  const Label hash2_zero = crypto::Hash(input2.zero, e_tweak);
  const Label hash2_one = crypto::Hash(input2.one, e_tweak);

  // Generator half gate ciphertext: H(A_0) xor H(A_1) xor (p2 * delta).
  Label g_ciphertext = crypto::XorLabels(hash1_zero, hash1_one);
  if (p2) {
    g_ciphertext = crypto::XorLabels(g_ciphertext, delta_);
  }

  // Evaluator half gate ciphertext: H(B_0) xor H(B_1) xor H(A_0).
  Label mid_ciphertext = crypto::XorLabels(hash2_zero, hash2_one);
  const Label e_ciphertext = crypto::XorLabels(mid_ciphertext, input1.zero);

  // G_0 = H(A_0) if p1 = 0,
  //     = H(A_1) xor (p2 * delta) if p1 = 1,
  // ==> G_a = H(A_a) xor (p1 * g_ciphertext)
  // ==> G_0 = H(A_0) xor (p1 * g_ciphertext)
  //
  // E_0 = H(B_0) if p2 = 0, 
  //     = H(B_1) xor H(A_0) if p2 = 1,
  // ==> E_b = H(B_b) xor (p2 * (e_ciphertext xor A_0))
  // ==> E_0 = H(B_0) xor (p2 * (e_ciphertext xor A_0))
  //
  // output.zero = G_0 xor E_0, where
  //             = H(A_0) xor (p1 * g_ciphertext) xor 
  //               H(B_0) xor (p2 * (e_ciphertext xor A_0))
  output.zero = crypto::XorLabels(hash1_zero, hash2_zero);
  if (p1) {
    output.zero = crypto::XorLabels(output.zero, g_ciphertext);
  }
  if (p2) {
    Label mid_output = crypto::XorLabels(e_ciphertext, input1.zero);
    output.zero = crypto::XorLabels(output.zero, mid_output); 
  }
  output.one = crypto::XorLabels(output.zero, delta_);

  garbled_gate.ciphertexts.push_back(g_ciphertext);
  garbled_gate.ciphertexts.push_back(e_ciphertext);
}

WireLabels Garbler::GenerateWireLabels(const std::optional<AesKey>& key,
                                       std::uint8_t output_value) {
  Label first_label;
  first_label = 
      key.has_value() ? crypto::Decrypt<Label, Ciphertext>(*key, Ciphertext{})
                      : crypto::GenerateLabel();

  const Label second_label = GenerateSecondLabel(first_label);

  WireLabels labels;
  labels.zero = output_value == 0 ? first_label : second_label;
  labels.one = output_value == 0 ? second_label : first_label;
  return labels;
}

Label Garbler::GenerateSecondLabel(const Label& first_label) {
  Label second_label;
  if (UseFreeXor(mode_)) {
    // second_label = first_label xor delta
    second_label = crypto::XorLabels(first_label, delta_);
  } else { 
    second_label = crypto::GenerateLabel();
    const std::uint8_t second_label_permutation_bit = (first_label[0] & 1) ^ 1;
    second_label[0] = (first_label[0] & ~1) | second_label_permutation_bit;
  }
  return second_label;
}

void Garbler::SaveGates(std::ofstream& file) const {
  const auto& circuit = static_cast<const GarbledCircuit&>(*garbled_circuit_);

  for (const auto& gate : circuit.gates) {
    utils::WriteUint32(file, static_cast<std::uint32_t>(gate.type));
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

}  // namespace optimized