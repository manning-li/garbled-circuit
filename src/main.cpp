#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

#include "circuit/dot_generator.h"
#include "circuit/parser.h"
#include "test/tester.h"

int main(int argc, char* argv[]) {
  if (argc < 2) {
    std::cerr << "Usage:\n"
          << argv[0] << " visualize <circuit_file.bf> <output_dot_file>\n"
          << "Visualize the circuit as a DOT graph.\n\n"

          << argv[0] << " plain <circuit_file.bf> <sample_file>\n"
          << "Evaluate the plain circuit.\n\n"

          << argv[0] << " yao <circuit_file.bf> <sample_file> [num_runs]\n"
          << "Evaluate the circuit using the basic Yao protocol.\n\n"

          << argv[0] << " optimized <circuit_file.bf> <sample_file> "
                         "<algorithm> [num_runs]\n"
          << "Evaluate the circuit using an optimized Yao protocol.\n"
          << "Available algorithms: pnp, grr3, free_xor, "
             "grr3_free_xor, half_gates.\n\n"

          << argv[0] << " all <circuit_file.bf> <sample_file> [num_runs]\n"
          << "Run all implementations and compare their results.\n\n"

          << "Default number of runs: 10.\n";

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
      if (argc == 4) {
        test::RunYaoGC(argv[2], argv[3]);
      } else if (argc == 5) {
        test::RunYaoGC(argv[2], argv[3], std::stoul(argv[4]));
      } else {
        throw std::runtime_error("Invalid params: yao");
      }

    } else if (mode == "optimized") {
      if (argc == 5) {
        test::RunOptimizedGC(argv[2], argv[3], argv[4]);
      } else if (argc == 6) {
        test::RunOptimizedGC(argv[2], argv[3], argv[4], std::stoul(argv[5]));
      } else {
        throw std::runtime_error("Invalid params: optimized");
      }

    } else if (mode == "all") {
      if (argc == 4) {
        test::RunAll(argv[2], argv[3]);
      } else if (argc == 5) {
        test::RunAll(argv[2], argv[3], std::stoul(argv[4]));
      } else {
        throw std::runtime_error("Invalid params: all");
      }

    } else {
      throw std::runtime_error("Invalid mode: " + mode);
    }

    return 0;
  } catch (const std::exception& e) {
    std::cerr << "Error: " << e.what() << '\n';
    return 1;
  }
}