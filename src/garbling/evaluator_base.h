#ifndef GARBLING_EVALUATOR_BASE_H
#define GARBLING_EVALUATOR_BASE_H

#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include "garbling/garbled_circuit.h"
#include "type.h"

namespace garbling {

class EvaluatorBase {
 public:
  virtual ~EvaluatorBase() = default;

  void LoadGarbledCircuit(const std::string& filename);

  std::vector<Label> LoadInputLabels(const std::string& filename);

  void ResetGarbledCircuit();

 protected:
  virtual std::unique_ptr<GarbledCircuitBase> CreateGarbledCircuit() const = 0;
  virtual void LoadGates(std::ifstream& file, std::size_t num_gates) = 0;

  std::unique_ptr<GarbledCircuitBase> garbled_circuit_;
  bool garbled_circuit_loaded_ = false;
};

}  // namespace garbling

#endif  // GARBLING_EVALUATOR_BASE_H