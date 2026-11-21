#ifndef GARBLING_EVALUATOR_BASE_H
#define GARBLING_EVALUATOR_BASE_H

#include <string>
#include <vector>

#include "garbling/garbled_circuit.h"
#include "type.h"

namespace garbling {

template <typename GarbledCircuitType>
class EvaluatorBase {
 public:
  void LoadGarbledCircuit(const std::string& filename);

  std::vector<Label> LoadInputLabels(
      const std::string& filename);

  void ResetGarbledCircuit();

 protected:
  GarbledCircuitType garbled_circuit_;
  bool garbled_circuit_loaded_ = false;
};

}  // namespace garbling

#include "garbling/evaluator_base.tpp"

#endif  // GARBLING_EVALUATOR_BASE_H