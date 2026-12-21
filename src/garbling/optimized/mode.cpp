#include "garbling/optimized/mode.h"

namespace optimized {

bool UseFreeXor(Mode mode) {
  switch (mode) {
    case Mode::kFreeXor:
    case Mode::kGrr3FreeXor:
    case Mode::kHalfGates:
      return true;
    case Mode::kPnP:
    case Mode::kGrr3:
      return false;
  }
  return false;
}

bool UseGrr3(Mode mode) {
  switch (mode) {
    case Mode::kGrr3:
    case Mode::kGrr3FreeXor:
      return true;
    case Mode::kPnP:
    case Mode::kFreeXor:
    case Mode::kHalfGates:
      return false;
  }
  return false;
}

bool UseHalfGates(Mode mode) {
  return mode == Mode::kHalfGates;
}

bool IsFreeXorGate(circuit::GateType gate_type, Mode mode) {
  return UseFreeXor(mode) &&
         (gate_type == circuit::GateType::XOR ||
          gate_type == circuit::GateType::XNOR);
}

bool IsHalfGate(circuit::GateType gate_type, Mode mode) {
  return UseHalfGates(mode) && gate_type == circuit::GateType::AND;
  // TODO: support NAND, OR, NOR by transformation
}

bool IsGrr3Gate(circuit::GateType gate_type, Mode mode) {
  if (!UseGrr3(mode)) {
    return false;
  }

  switch (gate_type) {
    case circuit::GateType::AND:
    case circuit::GateType::NAND:
    case circuit::GateType::NOR:
    case circuit::GateType::OR:
    case circuit::GateType::XNOR:
    case circuit::GateType::XOR:
      return true;
    default:
      return false;
  }
}

std::string_view ModeToString(Mode mode) {
  switch (mode) {
    case Mode::kPnP:
      return "pnp";
    case Mode::kGrr3:
      return "grr3";
    case Mode::kFreeXor:
      return "free_xor";
    case Mode::kGrr3FreeXor:
      return "grr3_free_xor";
    case Mode::kHalfGates:
      return "half_gates";
  }
  return "";
}

std::optional<Mode> ParseMode(std::string_view name) {
  for (Mode mode : kAllModes) {
    if (ModeToString(mode) == name) {
      return mode;
    }
  }
  return std::nullopt;
}

}  // namespace optimized