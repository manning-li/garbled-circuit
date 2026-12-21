#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

#include "circuit/dot_generator.h"
#include "circuit/parser.h"
#include "garbling/optimized/mode.h"
#include "test/tester.h"

int main(int argc, char* argv[]) {
  if (argc < 2) {
    std::cerr << "Usage:\n"
              << argv[0] << " visualize <circuit_file.bf> <output_dot_file>\n"
              << "      Visualize the circuit as a DOT graph.\n"
              << argv[0] << " plain <circuit_file.bf> <sample_file>\n"
              << "      Evaluate the plain circuit.\n"
              << argv[0] << " yao <circuit_file.bf> <sample_file>\n"
              << "      Evaluate the circuit using the basic Yao protocol.\n"
              << argv[0]
              << " optimized <circuit_file.bf> <sample_file> <algorithm>\n"
              << "      Evaluate the circuit using an optimized Yao protocol.\n"
              << "      Available algorithms: pnp, grr3, free_xor, "
                 "grr3_free_xor, half_gates\n"
              << argv[0] << " all <circuit_file.bf> <sample_file>\n"
              << "      Run all implementations and compare their results.\n";
    return 1;
  }

  const std::string mode = argv[1];

  try {
    if (mode == "visualize") {
      if (argc != 4) {
        throw std::runtime_error("Invalid params: visualize");
      }
      const circuit::Circuit circuit = circuit::ParseCircuit(argv[2]);
      circuit::GenerateDotFile(circuit, argv[3]);

    } else if (mode == "plain") {
      if (argc != 4) {
        throw std::runtime_error("Invalid params: plain");
      }
      test::RunPlainCircuit(argv[2], argv[3]);

    } else if (mode == "yao") {
      if (argc != 4) {
        throw std::runtime_error("Invalid params: yao");
      }
      test::RunYaoGC(argv[2], argv[3]);

    } else if (mode == "optimized") {
      if (argc != 5) {
        throw std::runtime_error("Invalid params: optimized");
      }
      const auto algorithm = optimized::ParseMode(argv[4]);

      if (!algorithm.has_value()) {
        throw std::runtime_error(
            "Invalid algorithm: " + std::string(argv[4]));
      }

      test::RunOptimizedGC(argv[2], argv[3], *algorithm);

    } else if (mode == "all") {
      if (argc != 4) {
        throw std::runtime_error("Invalid params: all");
      }
      test::RunAll(argv[2], argv[3]);

    } else {
      throw std::runtime_error("Invalid mode: " + mode);
    }

    return 0;
  } catch (const std::exception& e) {
    std::cerr << "Error: " << e.what() << '\n';
    return 1;
  }
}