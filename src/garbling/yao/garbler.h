#ifndef GARBLING_YAO_GARBLER_H
#define GARBLING_YAO_GARBLER_H

#include <cstdint>
#include <vector>

#include "circuit/circuit.h"
#include "garbling/garbled_circuit.h"
#include "garbling/yao/type.h"
#include "type.h"

namespace yao {

class Garbler {
 public:
  void GarbleCircuit(const circuit::Circuit& circuit);

  const GarbledCircuit& GetGarbledCircuit() const {
    return garbled_circuit_;
  }

  std::vector<Label> GetInputLabels(
      const std::vector<std::uint8_t>& inputs,
      std::size_t party_id) const;

  void SaveGarbledCircuit(const std::string& filename) const;
  void SaveInputLabels(
      const std::vector<Label>& labels,
      std::size_t party_id,
      const std::string& filename) const;
  
  std::vector<std::uint8_t> DecodeOutputLabels(
      const std::vector<Label>& output_labels) const;

private:
  WireLabels GenerateWireLabels();

  GarbledCircuit garbled_circuit_;
  std::vector<WireLabels> wire_labels_;
};

}  // namespace yao

#endif  // GARBLING_YAO_GARBLER_H
