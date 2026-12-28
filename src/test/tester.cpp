#include "test/tester.h"

#include <cctype>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <thread>
#include <vector>

#include "circuit/circuit.h"
#include "circuit/parser.h"
#include "circuit/evaluator.h"
#include "config.h"
#include "garbling/optimized/evaluator.h"
#include "garbling/optimized/garbler.h"
#include "garbling/optimized/mode.h"
#include "garbling/yao/evaluator.h"
#include "garbling/yao/garbler.h"
#include "test/rpc_client.h"
#include "test/rpc_server.h"
#include "type.h"
#include "utils/file_utils.h"
#include "utils/test_utils.h"

namespace test {

namespace {

constexpr int kRpcPort = 5001;

struct TestCase {
  std::vector<std::vector<std::uint8_t>> inputs;
  std::vector<std::uint8_t> expected_output;
  std::size_t line_number = 0;
};

struct StageTimes {
  double parsing = 0.0;
  double garbling = 0.0;
  double rpc_setup = 0.0;
  double transfer = 0.0;
  double evaluation = 0.0;
  double decoding = 0.0;
};

struct TestResults {
  StageTimes times;
  std::size_t total_cases = 0;
  std::size_t passed = 0;
  std::size_t failed = 0;

  void Print() const {
    std::cout << "Results: \n";
    std::cout << "Total cases: " << total_cases << "\n";
    std::cout << "Passed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";
  }
};

std::string GetGarbledCircuitFile(const std::string& mode) {
  return "garbled_circuit_" + mode + ".bin";
}

std::string GetGarblerInputLabelsFile(const std::string& mode) {
  return "g_input_labels_" + mode + ".bin";
}

std::string GetEvaluatorInputLabelsFile(const std::string& mode) {
  return "e_input_labels_" + mode + ".bin";
}

void RemoveModeFiles(const std::string& garbled_circuit_file,
                     const std::string& g_input_file,
                     const std::string& e_input_file) {
  std::filesystem::remove(garbled_circuit_file);
  std::filesystem::remove(g_input_file);
  std::filesystem::remove(e_input_file);
}

std::vector<TestCase> LoadTestCases(const std::string& sample_file,
                                    const circuit::Circuit& circuit) {
  std::ifstream file(sample_file);
  if (!file.is_open()) {
    throw std::runtime_error("Failed to open sample file: " + sample_file);
  }

  std::vector<TestCase> test_cases;
  std::istringstream line;
  std::size_t line_number = 0;

  while (utils::GetNextLine(file, line)) {
    ++line_number;
    if (line_number == 1) {
      continue;
    }

    const std::vector<std::string> fields = utils::ParseFields(line);
    if (fields.size() != circuit.input_sizes.size() + 1) {
      throw std::runtime_error(
          "Invalid fields, line " + std::to_string(line_number));
    }

    TestCase test_case;
    test_case.line_number = line_number;
    for (std::size_t i = 0; i < circuit.input_sizes.size(); ++i) {
      test_case.inputs.push_back(
          utils::HexToBits(fields[i], circuit.input_sizes[i]));
    }
    test_case.expected_output =
        utils::HexToBits(fields.back(), circuit.GetNumOutputs());
    test_cases.push_back(std::move(test_case));
  }

  return test_cases;
}

void VerifyOutput(const std::vector<std::uint8_t>& output,
                  const TestCase& test_case, TestResults& results) {
  if (output == test_case.expected_output) {
    ++results.passed;
  } else {
    ++results.failed;
    std::cout << "[FAIL] Line: " << test_case.line_number << "\n";
  }

  if (kDebug) {
    std::cout << "Line [" << test_case.line_number << "]"
              << ", expected_output: "
              << utils::BitsToHex(test_case.expected_output)
              << ", output: " << utils::BitsToHex(output) << "\n";
  }
}

double GetElapsedTimeMs(std::chrono::steady_clock::time_point start,
                        std::chrono::steady_clock::time_point end) {
  return std::chrono::duration<double, std::milli>(end - start).count();
}

void PrintStatistics(const std::vector<TestResults>& results,
                     const std::string& mode) {
  if (results.empty()) {
    throw std::invalid_argument("No results.");
  }

  StageTimes average_times;
  std::size_t total_cases = results.front().total_cases;
  std::size_t total_passed = 0;
  std::size_t total_failed = 0;

  for (const TestResults& result : results) {
    total_passed += result.passed;
    total_failed += result.failed;

    average_times.parsing += result.times.parsing;
    average_times.garbling += result.times.garbling;
    average_times.rpc_setup += result.times.rpc_setup;
    average_times.transfer += result.times.transfer;
    average_times.evaluation += result.times.evaluation;
    average_times.decoding += result.times.decoding;
  }

  const double num_runs = static_cast<double>(results.size());

  average_times.parsing /= num_runs;
  average_times.garbling /= num_runs;
  average_times.rpc_setup /= num_runs;
  average_times.transfer /= num_runs;
  average_times.evaluation /= num_runs;
  average_times.decoding /= num_runs;

  std::cout << "\nResults [" << mode << "]\n";
  std::cout << "Runs: " << results.size() << "\n";
  std::cout << "Test cases per run: " << total_cases << "\n";
  std::cout << "Total cases: " << total_cases * results.size() << "\n";
  std::cout << "Passed: " << total_passed << "\n";
  std::cout << "Failed: " << total_failed << "\n";

  std::cout << "\nAverage Stage Times (ms)\n";
  std::cout << "Parsing: " << average_times.parsing << "\n";
  std::cout << "Garbling: " << average_times.garbling << "\n";
  std::cout << "RPC setup: " << average_times.rpc_setup << "\n";
  std::cout << "Transfer: " << average_times.transfer << "\n";
  std::cout << "Evaluation: " << average_times.evaluation << "\n";
  std::cout << "Decoding: " << average_times.decoding << "\n";
}

}  // namespace

void RunAll(const std::string& circuit_file, const std::string& sample_file,
            std::size_t num_runs) {
  if (num_runs == 0) {
    throw std::invalid_argument("Invalid run times: 0.");
  }

  // For correctness validation, not involved in performance evaluation.
  if (kDebug) {
    RunPlainCircuit(circuit_file, sample_file);
  }

  RunYaoGC(circuit_file, sample_file, num_runs);
  RunOptimizedGC(circuit_file, sample_file, "pnp", num_runs);
  RunOptimizedGC(circuit_file, sample_file, "grr3", num_runs);
  RunOptimizedGC(circuit_file, sample_file, "free_xor", num_runs);
  RunOptimizedGC(circuit_file, sample_file, "grr3_free_xor", num_runs);
  RunOptimizedGC(circuit_file, sample_file, "half_gates", num_runs);
}

void RunPlainCircuit(const std::string& circuit_file,
                     const std::string& sample_file) {
  const circuit::Circuit circuit = circuit::ParseCircuit(circuit_file);
  const std::vector<TestCase> test_cases = LoadTestCases(sample_file, circuit);

  TestResults results;
  results.total_cases = test_cases.size();

  std::cout << "\nPlain Circuit\n";
  std::cout << "Test starts: " << circuit_file << "\n";

  for (const TestCase& test_case : test_cases) {
    std::vector<std::uint8_t> inputs;
    for (const auto& party_inputs : test_case.inputs) {
      inputs.insert(inputs.end(), party_inputs.begin(), party_inputs.end());
    }
    const std::vector<std::uint8_t> output =
        circuit::EvaluateCircuit(circuit, inputs);
    VerifyOutput(output, test_case, results);
  }

  results.Print();
}

template <typename Garbler, typename Evaluator>
TestResults RunGarbledCircuit(Garbler& garbler, Evaluator& evaluator,
                              const std::string& circuit_file,
                              const std::string& sample_file,
                              const std::string& mode) {
  // 1. Parsing.
  auto start = std::chrono::steady_clock::now();

  const circuit::Circuit circuit = circuit::ParseCircuit(circuit_file);
  if (circuit.input_sizes.size() != 2) {
    if (kDebug) {
      std::cout << "Input parties: " << circuit.input_sizes.size() << "\n";
    }
    throw std::runtime_error("Only supports 2 parties.");
  }

  const std::vector<TestCase> test_cases = LoadTestCases(sample_file, circuit);
  TestResults results;
  results.total_cases = test_cases.size();

  auto& times = results.times;
  times.parsing = GetElapsedTimeMs(start, std::chrono::steady_clock::now());

  // 2. Garbling.

  const std::string garbled_circuit_file = GetGarbledCircuitFile(mode);
  const std::string g_input_file = GetGarblerInputLabelsFile(mode);
  const std::string e_input_file = GetEvaluatorInputLabelsFile(mode);
  RemoveModeFiles(garbled_circuit_file, g_input_file, e_input_file);

  start = std::chrono::steady_clock::now();
  garbler.GarbleCircuit(circuit);
  times.garbling = GetElapsedTimeMs(start, std::chrono::steady_clock::now());

  // 3. RPC setup.

  start = std::chrono::steady_clock::now();

  RpcServer<Garbler> server(garbler);
  std::thread server_thread([&server]() {
    server.Start(kRpcPort);
  });

  // Make sure that the server finished initialization, binding and listening.
  std::this_thread::sleep_for(std::chrono::seconds(1));

  RpcClient client("127.0.0.1", kRpcPort);
  client.Connect();

  times.rpc_setup = GetElapsedTimeMs(start, std::chrono::steady_clock::now());

  // 4. Transfer, evaluation and decoding.

  start = std::chrono::steady_clock::now();
  client.RequestGarbledCircuit(garbled_circuit_file);
  evaluator.LoadGarbledCircuit(garbled_circuit_file);
  times.transfer = GetElapsedTimeMs(start, std::chrono::steady_clock::now());

  for (const TestCase& test_case : test_cases) {
    const auto& g_inputs = test_case.inputs[0];
    const auto& e_inputs = test_case.inputs[1];

    start = std::chrono::steady_clock::now();
    client.RequestInputLabels(g_inputs, 0, g_input_file);
    const auto g_input_labels = evaluator.LoadInputLabels(g_input_file);
    // TODO(low priority): Use OT instead.
    client.RequestInputLabels(e_inputs, 1, e_input_file);
    const auto e_input_labels = evaluator.LoadInputLabels(e_input_file);
    times.transfer += GetElapsedTimeMs(start, std::chrono::steady_clock::now());

    start = std::chrono::steady_clock::now();
    const std::vector<Label> output_labels = evaluator.Evaluate(
        g_input_labels, e_input_labels, 0, 1);
    times.evaluation += GetElapsedTimeMs(
        start, std::chrono::steady_clock::now());

    start = std::chrono::steady_clock::now();
    // TODO(low priority): Use proper output decoding instead.
    const std::vector<std::uint8_t> output =
        client.RequestOutput(output_labels);
    VerifyOutput(output, test_case, results);
    times.decoding += GetElapsedTimeMs(start, std::chrono::steady_clock::now());
  }

  client.CloseSockets();
  server_thread.join();
  return results;
}

template TestResults RunGarbledCircuit<yao::Garbler, yao::Evaluator>(
    yao::Garbler& garbler, yao::Evaluator& evaluator,
    const std::string& circuit_file, const std::string& sample_file,
    const std::string& mode);
template TestResults RunGarbledCircuit<optimized::Garbler, optimized::Evaluator>(
    optimized::Garbler& garbler, optimized::Evaluator& evaluator,
    const std::string& circuit_file, const std::string& sample_file,
    const std::string& mode);

void RunYaoGC(const std::string& circuit_file, const std::string& sample_file,
              std::size_t num_runs) {
  if (num_runs == 0) {
    throw std::invalid_argument("Invalid run times: 0.");
  }

  const std::string mode = "yao";
  std::cout << "\nTest starts: " << circuit_file << " [" << mode << "]\n";

  std::vector<TestResults> results;
  for (std::size_t i = 0; i < num_runs; ++i) {
    yao::Garbler garbler;
    yao::Evaluator evaluator;
    results.push_back(
        RunGarbledCircuit(garbler, evaluator, circuit_file, sample_file, mode));
  }
  PrintStatistics(results, mode);
}

void RunOptimizedGC(const std::string& circuit_file,
                    const std::string& sample_file,
                    const std::string& mode,
                    std::size_t num_runs) {
  if (num_runs == 0) {
    throw std::invalid_argument("Invalid run times: 0.");
  }

  const auto parsed_mode = optimized::ParseMode(mode);
  if (!parsed_mode.has_value()) {
    throw std::runtime_error("Invalid optimized mode: " + mode);
  }

  std::cout << "\nTest starts: " << circuit_file << " [" << mode << "]\n";

  std::vector<TestResults> results;
  for (std::size_t i = 0; i < num_runs; ++i) {
    optimized::Garbler garbler(*parsed_mode);
    optimized::Evaluator evaluator;
    results.push_back(
        RunGarbledCircuit(garbler, evaluator, circuit_file, sample_file, mode));
  }
  PrintStatistics(results, mode);
}

}  // namespace test
