#ifndef GARBLING_PNP_GARBLER_H
#define GARBLING_PNP_GARBLER_H

#include "circuit/circuit.h"
#include "garbling/garbler_base.h"
#include "garbling/pnp/type.h"
#include "type.h"

namespace pnp {

class Garbler : public garbling::GarblerBase<GarbledCircuit> {
 public:
  void GarbleCircuit(const circuit::Circuit& circuit);

 private:
  WireLabels GenerateWireLabels();
};

}  // namespace pnp

#endif  // GARBLING_PNP_GARBLER_H
