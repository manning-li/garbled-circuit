#include <exception>
#include <iostream>
#include <string>

#include "test/tester.h"

// TODO: Move to test.
#include "circuit/dot_generator.h"
#include "circuit/parser.h"
#include "garbling/yao/garbler.h"
#include "garbling/yao/evaluator.h"
#include "garbling/pnp/garbler.h"
#include "garbling/pnp/evaluator.h"
#include "garbling/grr3_pnp/garbler.h"
#include "garbling/grr3_pnp/evaluator.h"

int main(int argc, char* argv[]) {
  if (argc < 3) {
    std::cerr << "Usage:\n"
              << argv[0] << " visualize <circuit_file> <output_dot_file>\n"
              << argv[0] << " evaluate <circuit_file> <sample_file>\n"
              << argv[0] << " garble <circuit_file> <sample_file> <algorithm>\n"
              << "  available algorithms: yao, pnp, grr3_pnp\n"
              << argv[0] << " test <circuit_file> <sample_file>\n";
    return 1;
  }

  const std::string mode = argv[1];

  try {
    if (mode == "visualize") {
      if (argc != 4) {
        throw std::runtime_error("Invalid params: visualize");
      }
      // TODO: Move to test.
      const circuit::Circuit circuit = circuit::ParseCircuit(argv[2]);
      circuit::GenerateDotFile(circuit, argv[3]);

    } else if (mode == "evaluate") {
      if (argc != 4) {
        throw std::runtime_error("Invalid params: evaluate");
      }
      test::RunPlainCircuit(argv[2], argv[3]);

    } else if (mode == "garble") {
      if (argc != 5) {
        throw std::runtime_error("Invalid params: garble");
      }
      // TODO: Move to test.
      const std::string algorithm = argv[4];
      if (algorithm == "yao") {
        test::RunGarbledCircuit<yao::Garbler, yao::Evaluator>(
            argv[2], argv[3], algorithm);
      } else if (algorithm == "pnp") {
        test::RunGarbledCircuit<pnp::Garbler, pnp::Evaluator>(
            argv[2], argv[3], algorithm);
      } else if (algorithm == "grr3_pnp") {
        test::RunGarbledCircuit<grr3_pnp::Garbler, grr3_pnp::Evaluator>(
            argv[2], argv[3], algorithm);
      } else {
        throw std::runtime_error("Invalid algorithm: " + algorithm);
      }

    } else if (mode == "test") {
      if (argc != 4) {
        throw std::runtime_error("Invalid params: test");
      }
      test::Run(argv[2], argv[3]);

    } else {
      throw std::runtime_error("Invalid mode: " + mode);
    }

    return 0;
  } catch (const std::exception& e) {
    std::cerr << "Error: " << e.what() << '\n';
    return 1;
  }
}