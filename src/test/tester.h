#ifndef TESTER_H
#define TESTER_H

#include <string>

namespace test {

void Run(const std::string& circuit_file, const std::string& sample_file);

void RunPlainCircuit(
    const std::string& circuit_file, const std::string& sample_file);

template <typename GarblerType, typename EvaluatorType>
void RunGarbledCircuit(
    const std::string& circuit_file, const std::string& sample_file,
    const std::string& algorithm_name);

}  // namespace test

#endif  // TESTER_H