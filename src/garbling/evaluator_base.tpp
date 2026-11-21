#ifndef GARBLING_EVALUATOR_BASE_TPP
#define GARBLING_EVALUATOR_BASE_TPP

#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>

#include "utils/file_utils.h"

namespace garbling {

template <typename GarbledCircuitType>
void EvaluatorBase<GarbledCircuitType>::LoadGarbledCircuit(
    const std::string& filename) {
  if (garbled_circuit_loaded_) {
    throw std::runtime_error("File garbled_circuit.bin already loaded.");
  }

  std::ifstream file(filename, std::ios::binary);
  if (!file.is_open()) {
    throw std::runtime_error("Failed to open garbled_circuit.bin.");
  }

  char magic[4];
  file.read(magic, 4);
  if (!file || std::string(magic, 4) != "CHII") {
    throw std::runtime_error("Invalid garbled_circuit.bin.");
  }

  const std::uint32_t version = utils::ReadUint32(file);
  if (version != 1) {
    throw std::runtime_error("Invalid version.");
  }

  // Read header.

  GarbledCircuitType circuit;
  circuit.num_wires = static_cast<std::size_t>(utils::ReadUint64(file));
  const std::size_t num_gates = static_cast<std::size_t>(utils::ReadUint64(file));
  
  const std::size_t num_input_parties = utils::ReadSize32(file);
  circuit.input_sizes.resize(num_input_parties);
  for (std::size_t& size : circuit.input_sizes) {
    size = static_cast<std::size_t>(utils::ReadUint64(file));
  }

  const std::size_t num_output_parties = utils::ReadSize32(file);
  circuit.output_sizes.resize(num_output_parties);
  for (std::size_t& size : circuit.output_sizes) {
    size = static_cast<std::size_t>(utils::ReadUint64(file));
  }

  // Read gates.

  circuit.gates.reserve(num_gates);

  for (std::size_t i = 0; i < num_gates; ++i) {
    // Avoid specifying the GarbledGate type.
    // It will be deduced in compile time.
    circuit.gates.emplace_back();
    auto& gate = circuit.gates.back();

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
  }
  garbled_circuit_ = std::move(circuit);
  garbled_circuit_loaded_ = true;
}

template <typename GarbledCircuitType>
std::vector<Label> EvaluatorBase<GarbledCircuitType>::LoadInputLabels(
    const std::string& filename) {
  if (!garbled_circuit_loaded_) {
    throw std::runtime_error("File garbled_circuit.bin not loaded.");
  }

  std::ifstream file(filename, std::ios::binary);
  if (!file.is_open()) {
    throw std::runtime_error("Failed to open input_labels.bin.");
  }

  char magic[4];
  file.read(magic, 4);
  if (!file || std::string(magic, 4) != "KAWA") {
    throw std::runtime_error("Invalid input_labels.bin.");
  }

  const std::uint32_t version = utils::ReadUint32(file);
  if (version != 1) {
    throw std::runtime_error("Invalid version.");
  }

  std::size_t party_id = utils::ReadUint32(file);
  if (party_id >= garbled_circuit_.input_sizes.size()) {
    throw std::runtime_error("Invalid party ID.");
  }

  const std::size_t num_labels =
      static_cast<std::size_t>(utils::ReadUint64(file));
  if (num_labels != garbled_circuit_.input_sizes[party_id]) {
    throw std::runtime_error("Invalid input labels number.");
  }

  std::vector<Label> labels;
  labels.reserve(num_labels);
  for (std::size_t i = 0; i < num_labels; ++i) {
    Label label{};
    file.read(reinterpret_cast<char*>(label.data()), label.size());
    if (!file) {
      throw std::runtime_error("Failed to read input label.");
    }
    labels.push_back(label);
  }
  return labels;
}

template <typename GarbledCircuitType>
void EvaluatorBase<GarbledCircuitType>::ResetGarbledCircuit() {
  garbled_circuit_ = GarbledCircuitType{};
  garbled_circuit_loaded_ = false;
}

}  // namespace garbling

#endif  // GARBLING_EVALUATOR_BASE_TPP