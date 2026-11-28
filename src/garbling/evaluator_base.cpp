#include "garbling/evaluator_base.h"

#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>

#include "utils/file_utils.h"

namespace garbling {

void EvaluatorBase::LoadGarbledCircuit(const std::string& filename) {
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

  // Create the concrete GarbledCircuit.
  garbled_circuit_ = CreateGarbledCircuit();

  // Read header.
  garbled_circuit_->num_wires =
      static_cast<std::size_t>(utils::ReadUint64(file));
  garbled_circuit_->num_gates =
      static_cast<std::size_t>(utils::ReadUint64(file));

  const std::size_t num_input_parties = utils::ReadSize32(file);
  garbled_circuit_->input_sizes.resize(num_input_parties);
  for (std::size_t& size : garbled_circuit_->input_sizes) {
    size = static_cast<std::size_t>(utils::ReadUint64(file));
  }

  const std::size_t num_output_parties = utils::ReadSize32(file);
  garbled_circuit_->output_sizes.resize(num_output_parties);
  for (std::size_t& size : garbled_circuit_->output_sizes) {
    size = static_cast<std::size_t>(utils::ReadUint64(file));
  }

  // Read gates.
  LoadGates(file, garbled_circuit_->num_gates);

  garbled_circuit_loaded_ = true;
}

std::vector<Label> EvaluatorBase::LoadInputLabels(const std::string& filename) {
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

  const std::size_t party_id = utils::ReadUint32(file);
  if (party_id >= garbled_circuit_->input_sizes.size()) {
    throw std::runtime_error("Invalid party ID.");
  }

  const std::size_t num_labels =
      static_cast<std::size_t>(utils::ReadUint64(file));
  if (num_labels != garbled_circuit_->input_sizes[party_id]) {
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

void EvaluatorBase::ResetGarbledCircuit() {
  garbled_circuit_.reset();
  garbled_circuit_loaded_ = false;
}

}  // namespace garbling