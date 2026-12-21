#ifndef TESTER_H
#define TESTER_H

#include "garbling/optimized/mode.h"

#include <string>

namespace test {

void RunAll(const std::string& circuit_file, const std::string& sample_file);
void RunPlainCircuit(const std::string& circuit_file,
                     const std::string& sample_file);
void RunYaoGC(const std::string& circuit_file, const std::string& sample_file);
void RunOptimizedGC(const std::string& circuit_file,
                    const std::string& sample_file,
                    optimized::Mode mode);

}  // namespace test

#endif  // TESTER_H