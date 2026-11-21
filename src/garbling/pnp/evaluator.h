#ifndef GARBLING_PNP_EVALUATOR_H
#define GARBLING_PNP_EVALUATOR_H

#include <vector>

#include "garbling/evaluator_base.h"
#include "garbling/pnp/type.h"

namespace pnp {

class Evaluator : public garbling::EvaluatorBase<GarbledCircuit> {
 public:
  std::vector<Label> Evaluate(
      const std::vector<Label>& g_input_labels,
      const std::vector<Label>& e_input_labels,
      std::size_t g_party_id, std::size_t e_party_id) const;
};

}  // namespace pnp

#endif  // GARBLING_PNP_EVALUATOR_H