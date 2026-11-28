#ifndef GARBLING_PNP_TYPES_H
#define GARBLING_PNP_TYPES_H

#include "garbling/garbled_circuit.h"
#include "type.h"

namespace pnp {

using Ciphertext = Ciphertext16;
using Plaintext = Plaintext16;

struct GarbledGate : public garbling::GarbledGateBase {
  std::vector<Ciphertext> ciphertexts;
};

struct GarbledCircuit : public garbling::GarbledCircuitBase {
  std::vector<GarbledGate> gates;
};

}  // namespace pnp

#endif  // GARBLING_PNP_TYPES_H