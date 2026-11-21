#ifndef GARBLING_PNP_TYPES_H
#define GARBLING_PNP_TYPES_H

#include "garbling/garbled_circuit.h"
#include "type.h"

namespace pnp {

using GarbledGate = garbling::GarbledGate<Ciphertext16>;
using GarbledCircuit = garbling::GarbledCircuit<Ciphertext16>;

using Ciphertext = Ciphertext16;
using Plaintext = Plaintext16;

}  // namespace pnp

#endif  // GARBLING_PNP_TYPES_H