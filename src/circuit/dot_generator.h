#ifndef DOT_GENERATOR_H
#define DOT_GENERATOR_H

#include <string>

#include "circuit/circuit.h"

namespace circuit {

void GenerateDotFile(const Circuit& circuit, const std::string& filename);

}  // namespace circuit

#endif  // DOT_GENERATOR_H