#ifndef TESTER_H
#define TESTER_H

#include <string>

namespace test {

void RunAll(const std::string& circuit_file,
            const std::string& sample_file,
            std::size_t num_runs = 10);

void RunPlainCircuit(const std::string& circuit_file,
                     const std::string& sample_file);

void RunYaoGC(const std::string& circuit_file,
              const std::string& sample_file,
              std::size_t num_runs = 10);

void RunOptimizedGC(const std::string& circuit_file,
                    const std::string& sample_file,
                    const std::string& mode,
                    std::size_t num_runs = 10);
}  // namespace test

#endif  // TESTER_H