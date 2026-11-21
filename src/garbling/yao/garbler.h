#ifndef GARBLING_YAO_GARBLER_H
#define GARBLING_YAO_GARBLER_H

#include "circuit/circuit.h"
#include "garbling/garbler_base.h"
#include "garbling/yao/type.h"
#include "type.h"

namespace yao {

class Garbler : public garbling::GarblerBase<GarbledCircuit> {
 public:
  void GarbleCircuit(const circuit::Circuit& circuit);

 private:
  WireLabels GenerateWireLabels();
};

}  // namespace yao

#endif  // GARBLING_YAO_GARBLER_H
