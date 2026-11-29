#ifndef GARBLING_GRR3_PNP_EVALUATOR_H
#define GARBLING_GRR3_PNP_EVALUATOR_H

#include <vector>

#include "garbling/evaluator_base.h"
#include "garbling/grr3_pnp/type.h"

namespace grr3_pnp {

class Evaluator : public garbling::EvaluatorBase {
 public:
  std::vector<Label> Evaluate(
      const std::vector<Label>& g_input_labels,
      const std::vector<Label>& e_input_labels,
      std::size_t g_party_id, std::size_t e_party_id) const;

 protected:
  std::unique_ptr<garbling::GarbledCircuitBase>
  CreateGarbledCircuit() const override {
    return std::make_unique<GarbledCircuit>();
  }

  void LoadGates(std::ifstream& file, std::size_t num_gates) override;
};

}  // namespace grr3_pnp

#endif  // GARBLING_GRR3_PNP_EVALUATOR_H