#ifndef GARBLING_OPTIMIZED_TYPES_H
#define GARBLING_OPTIMIZED_TYPES_H

#include "garbling/garbled_circuit.h"
#include "type.h"

namespace optimized {

enum class GarbledGateType : std::uint32_t {
  kStandard,
  kGrr3,
  kFreeXor,
  kHalfGate
};

using Ciphertext = Ciphertext16;
using Plaintext = Plaintext16;

struct GarbledGate : public garbling::GarbledGateBase {
  GarbledGateType type = GarbledGateType::kStandard;
  std::vector<Ciphertext> ciphertexts;
};

struct GarbledCircuit : public garbling::GarbledCircuitBase {
  std::vector<GarbledGate> gates;
};

}  // namespace optimized

#endif  // GARBLING_OPTIMIZED_TYPES_H