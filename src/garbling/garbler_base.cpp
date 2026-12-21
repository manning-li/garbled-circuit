#include "garbling/garbler_base.h"

#include <fstream>
#include <stdexcept>

#include "utils/file_utils.h"

namespace garbling {

std::vector<Label> GarblerBase::GetInputLabels(
    const std::vector<std::uint8_t>& inputs, std::size_t party_id) const {
  
  if (party_id >= garbled_circuit_->input_sizes.size()) {
    throw std::runtime_error("Invalid party id.");
  }
  if (inputs.size() != garbled_circuit_->input_sizes[party_id]) {
    throw std::runtime_error("Invalid input size.");
  }

  std::size_t wire_index = 0;
  for (std::size_t i = 0; i < party_id; ++i) {
    wire_index += garbled_circuit_->input_sizes[i];
  }

  std::vector<Label> labels;
  for (std::size_t i = 0; i < inputs.size(); ++i) {
    if (inputs[i] > 1) {
      throw std::runtime_error("Invalid input value.");
    }
    const WireLabels& wire_labels = wire_labels_[wire_index + i];
    labels.push_back(inputs[i] == 0 ? wire_labels.zero
                                    : wire_labels.one);
  }

  return labels;
}

void GarblerBase::SaveGarbledCircuit(const std::string& filename) const {

  std::ofstream file(filename, std::ios::binary);
  if (!file.is_open()) {
    throw std::runtime_error("Failed to open garbled_circuit.bin.");
  }

  file.write("CHII", 4);
  utils::WriteUint32(file, 1);
  utils::WriteUint64(file, garbled_circuit_->num_wires);
  utils::WriteUint64(file, garbled_circuit_->num_gates);
  utils::WriteSize32(file, garbled_circuit_->input_sizes.size());
  for (std::size_t size : garbled_circuit_->input_sizes) {
    utils::WriteUint64(file, size);
  }
  utils::WriteSize32(file, garbled_circuit_->output_sizes.size());
  for (std::size_t size : garbled_circuit_->output_sizes) {
    utils::WriteUint64(file, size);
  }

  SaveGates(file);

  if (!file) {
    throw std::runtime_error("Failed to write garbled_circuit.bin.");
  }
}

void GarblerBase::SaveInputLabels(const std::vector<Label>& labels,
                                  std::size_t party_id,
                                  const std::string& filename) const {
  std::ofstream file(filename, std::ios::binary);
  if (!file.is_open()) {
    throw std::runtime_error("Failed to open input_labels.bin.");
  }

  file.write("KAWA", 4);
  utils::WriteUint32(file, 1);
  utils::WriteSize32(file, party_id);
  utils::WriteUint64(file, labels.size());

  for (std::size_t i = 0; i < labels.size(); ++i) {
    file.write(
        reinterpret_cast<const char*>(labels[i].data()), labels[i].size());
  }

  if (!file) {
    throw std::runtime_error("Failed to write input_labels.bin.");
  }
}

std::vector<std::uint8_t> GarblerBase::DecodeOutputLabels(
    const std::vector<Label>& output_labels) const {

  std::vector<std::uint8_t> outputs;

  const std::size_t num_outputs = garbled_circuit_->GetNumOutputs();
  const std::size_t index = garbled_circuit_->num_wires - num_outputs;

  for (std::size_t i = 0; i < num_outputs; ++i) {
    const auto& wire_labels = wire_labels_[index + i];
    if (output_labels[i] == wire_labels.zero) {
      outputs.push_back(0);
    } else if (output_labels[i] == wire_labels.one) {
      outputs.push_back(1);
    } else {
      throw std::runtime_error("Invalid output label");
    }
  }
  return outputs;
}

}  // namespace garbling