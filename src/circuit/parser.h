#ifndef CIRCUIT_PARSER_H
#define CIRCUIT_PARSER_H

#include <string>

#include "circuit/circuit.h"

namespace circuit {

Circuit ParseCircuit(const std::string& filename);

}  // namespace circuit

#endif  // CIRCUIT_PARSER_H
