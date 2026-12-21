#ifndef GARBLING_OPTIMIZED_MODE_H
#define GARBLING_OPTIMIZED_MODE_H

#include <array>
#include <optional>
#include <string_view>

#include "circuit/circuit.h"

namespace optimized {

// All modes use Point-and-Permute as the common baseline.
enum class Mode {
  kPnP,          // pnp
  kGrr3,         // pnp + grr3
  kFreeXor,      // pnp + free_xor
  kGrr3FreeXor,  // pnp + grr3 + free_xor
  kHalfGates,    // pnp + free_xor + half_gates (implies free_xor and grr)
};

inline constexpr std::array<Mode, 5> kAllModes = {
    Mode::kPnP,
    Mode::kGrr3,
    Mode::kFreeXor,
    Mode::kGrr3FreeXor,
    Mode::kHalfGates,
};

bool UseFreeXor(Mode mode);
bool UseGrr3(Mode mode);
bool UseHalfGates(Mode mode);

bool IsFreeXorGate(circuit::GateType gate_type, Mode mode);
bool IsHalfGate(circuit::GateType gate_type, Mode mode);
bool IsGrr3Gate(circuit::GateType gate_type, Mode mode);

std::string_view ModeToString(Mode mode);
std::optional<Mode> ParseMode(std::string_view name);

}  // namespace optimized

#endif  // GARBLING_OPTIMIZED_MODE_H