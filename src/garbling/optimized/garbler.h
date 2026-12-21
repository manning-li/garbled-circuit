#ifndef GARBLING_OPTIMIZED_GARBLER_H
#define GARBLING_OPTIMIZED_GARBLER_H

#include <optional>

#include "circuit/circuit.h"
#include "garbling/garbler_base.h"
#include "garbling/optimized/mode.h"
#include "garbling/optimized/type.h"
#include "type.h"

namespace optimized {

class Garbler : public garbling::GarblerBase {
 public:
  explicit Garbler(Mode mode);
  void GarbleCircuit(const circuit::Circuit& circuit);

 private:
  void GarbleGate(const circuit::Gate& gate, GarbledGate& garbled_gate);
  void GarbleFreeXorGate(const circuit::Gate& gate);
  void GarbleHalfGate(const circuit::Gate& gate, GarbledGate& garbled_gate);

  WireLabels GenerateWireLabels(
      const std::optional<AesKey>& key = std::nullopt,
      std::uint8_t output_value = 0);
  Label GenerateSecondLabel(const Label& first_label);

  void SaveGates(std::ofstream& file) const override;

  const Mode mode_;
  Label delta_{};
};

}  // namespace optimized

#endif  // GARBLING_OPTIMIZED_GARBLER_H
