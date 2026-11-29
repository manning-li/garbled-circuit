#ifndef GARBLING_GRR3_PNP_GARBLER_H
#define GARBLING_GRR3_PNP_GARBLER_H

#include "circuit/circuit.h"
#include "garbling/garbler_base.h"
#include "garbling/grr3_pnp/type.h"
#include "type.h"

namespace grr3_pnp {

class Garbler : public garbling::GarblerBase {
 public:
  Garbler() { garbled_circuit_ = std::make_unique<GarbledCircuit>(); }
  void GarbleCircuit(const circuit::Circuit& circuit);

 private:
  WireLabels GenerateWireLabels();
  WireLabels GenerateWireLabelsFromKey(
    const AesKey& key, std::uint8_t output_value);

  void SaveGates(std::ofstream& file) const override;
};

}  // namespace grr3_pnp

#endif  // GARBLING_GRR3_PNP_GARBLER_H
