#ifndef GARBLING_YAO_TYPES_H
#define GARBLING_YAO_TYPES_H

#include "garbling/garbled_circuit.h"
#include "type.h"

namespace yao {

using Ciphertext = Ciphertext32;
using Plaintext = Plaintext32;

struct GarbledGate : public garbling::GarbledGateBase {
  std::vector<Ciphertext> ciphertexts;
};

struct GarbledCircuit : public garbling::GarbledCircuitBase {
  std::vector<GarbledGate> gates;
};

}  // namespace yao

#endif  // GARBLING_YAO_TYPES_H