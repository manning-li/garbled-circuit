#ifndef GARBLING_YAO_EVALUATOR_H
#define GARBLING_YAO_EVALUATOR_H

#include <vector>

#include "garbling/evaluator_base.h"
#include "garbling/yao/type.h"

namespace yao {

class Evaluator : public garbling::EvaluatorBase<GarbledCircuit> {
 public:
  std::vector<Label> Evaluate(
      const std::vector<Label>& g_input_labels,
      const std::vector<Label>& e_input_labels,
      std::size_t g_party_id, std::size_t e_party_id) const;
};

}  // namespace yao

#endif  // GARBLING_YAO_EVALUATOR_H