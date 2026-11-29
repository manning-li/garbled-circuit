#include "circuit/dot_generator.h"

#include <fstream>
#include <stdexcept>
#include <string>

namespace circuit {

namespace {

std::string GateTypeToString(GateType type) {
  switch (type) {
    case GateType::AND:
      return "AND";
    case GateType::EQ:
      return "EQ";
    case GateType::EQW:
      return "EQW";
    case GateType::ERR:
      return "ERR";
    case GateType::INV:
      return "INV";
    case GateType::NAND:
      return "NAND";
    case GateType::NOR:
      return "NOR";
    case GateType::NOT:
      return "NOT";
    case GateType::OR:
      return "OR";
    case GateType::XNOR:
      return "XNOR";
    case GateType::XOR:
      return "XOR";
  }
  return "UNKNOWN";
}

}  // namespace

void GenerateDotFile(const Circuit& circuit, const std::string& filename) {
  std::ofstream file(filename);
  if (!file.is_open()) {
    throw std::runtime_error("Failed to open file: " + filename);
  }

  const std::size_t num_inputs = circuit.GetNumInputs();
  const std::size_t num_outputs = circuit.GetNumOutputs();
  const std::size_t first_output_wire = circuit.num_wires - num_outputs;

  file << "digraph Circuit {\n";
  file << "  rankdir=LR;\n";
  file << "  node [fontname=\"Helvetica\"];\n";
  file << "  edge [fontname=\"Helvetica\"];\n\n";

  // Generate wire nodes.
  for (std::size_t i = 0; i < circuit.num_wires; ++i) {
    file << "  w" << i << " [label=\"w" << i << "\", shape=circle";
    if (i < num_inputs) {
      file << ", style=filled, fillcolor=lightblue";
    } else if (i >= first_output_wire) {
      file << ", style=filled, fillcolor=lightgreen";
    }
    file << "];\n";
  }

  file << "\n";

  // Generate gate nodes and their connections.
  for (std::size_t i = 0; i < circuit.gates.size(); ++i) {
    const Gate& gate = circuit.gates[i];
    file << "  gate" << i << " [label=\"" << GateTypeToString(gate.type)
         << "\", shape=box, style=filled, fillcolor=lightyellow];\n";

    // EQ gate uses inputs[0] as a constant value, not a wire index.
    if (gate.type == GateType::EQ) {
      if (!gate.inputs.empty()) {
        file << "  gate" << i << " [xlabel=\"constant: " << gate.inputs[0] 
             << "\"];\n";
      }
    } else {
      for (const std::size_t input : gate.inputs) {
        file << "  w" << input << " -> gate" << i << ";\n";
      }
    }

    file << "  gate" << i << " -> w" << gate.output << ";\n";
  }

  file << "}\n";
}

}  // namespace circuit