#ifndef GARBLING_GARBLER_BASE_H
#define GARBLING_GARBLER_BASE_H

#include <cstdint>
#include <vector>

#include "garbling/garbled_circuit.h"
#include "type.h"

namespace garbling {

class GarblerBase {
 public:
  virtual ~GarblerBase() = default;

  const GarbledCircuitBase& GetGarbledCircuit() const {
    return *garbled_circuit_;
  }
  const GarbledCircuitBase* GetGarbledCircuitPtr() const {
    return garbled_circuit_.get();
  }

  std::vector<Label> GetInputLabels(const std::vector<std::uint8_t>& inputs,
                                    std::size_t party_id) const;

  void SaveGarbledCircuit(const std::string& filename) const;

  void SaveInputLabels(const std::vector<Label>& labels,
                       std::size_t party_id,
                       const std::string& filename) const;

  std::vector<std::uint8_t> DecodeOutputLabels(
      const std::vector<Label>& output_labels) const;

 protected:
  virtual void SaveGates(std::ofstream& file) const = 0;

  std::unique_ptr<GarbledCircuitBase> garbled_circuit_;
  std::vector<WireLabels> wire_labels_;
};

}  // namespace garbling

#endif  // GARBLING_GARBLER_BASE_H