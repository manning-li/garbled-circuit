#ifndef GARBLING_YAO_TYPES_H
#define GARBLING_YAO_TYPES_H

#include "garbling/garbled_circuit.h"
#include "type.h"

namespace yao {

using GarbledGate = garbling::GarbledGate<Ciphertext32>;
using GarbledCircuit = garbling::GarbledCircuit<Ciphertext32>;

using Ciphertext = Ciphertext32;
using Plaintext = Plaintext32;

}  // namespace yao

#endif  // GARBLING_YAO_TYPES_H