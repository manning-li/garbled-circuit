#ifndef GARBLING_PNP_GARBLER_H
#define GARBLING_PNP_GARBLER_H

#include "circuit/circuit.h"
#include "garbling/garbler_base.h"
#include "garbling/pnp/type.h"
#include "type.h"

namespace pnp {

class Garbler : public garbling::GarblerBase {
 public:
  Garbler() { garbled_circuit_ = std::make_unique<GarbledCircuit>(); }
  void GarbleCircuit(const circuit::Circuit& circuit);

 private:
  WireLabels GenerateWireLabels();
  void SaveGates(std::ofstream& file) const override;
};

}  // namespace pnp

#endif  // GARBLING_PNP_GARBLER_H
