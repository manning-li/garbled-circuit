#ifndef GARBLING_GRR3_PNP_TYPES_H
#define GARBLING_GRR3_PNP_TYPES_H

#include "garbling/garbled_circuit.h"
#include "type.h"

namespace grr3_pnp {

using Ciphertext = Ciphertext16;
using Plaintext = Plaintext16;

struct GarbledGate : public garbling::GarbledGateBase {
  std::vector<Ciphertext> ciphertexts;
};

struct GarbledCircuit : public garbling::GarbledCircuitBase {
  std::vector<GarbledGate> gates;
};

}  // namespace grr3_pnp

#endif  // GARBLING_GRR3_PNP_TYPES_H