#include <nexussim/diagnostics/Diagnostic.hpp>

namespace nexussim::diagnostics {

const char* diagnosticSeverityToString(DiagnosticSeverity severity) noexcept {
  switch (severity) {
    case DiagnosticSeverity::Fatal:   return "fatal";
    case DiagnosticSeverity::Error:   return "error";
    case DiagnosticSeverity::Warning: return "warning";
    case DiagnosticSeverity::Info:    return "info";
    case DiagnosticSeverity::Hint:    return "hint";
  }
  return "unknown";
}

const char* diagnosticCategoryToString(DiagnosticCategory category) noexcept {
  switch (category) {
    case DiagnosticCategory::Code:            return "code";
    case DiagnosticCategory::Build:           return "build";
    case DiagnosticCategory::Board:           return "board";
    case DiagnosticCategory::Pin:             return "pin";
    case DiagnosticCategory::Wiring:          return "wiring";
    case DiagnosticCategory::Protocol:        return "protocol";
    case DiagnosticCategory::Power:           return "power";
    case DiagnosticCategory::Battery:         return "battery";
    case DiagnosticCategory::Current:         return "current";
    case DiagnosticCategory::Thermal:         return "thermal";
    case DiagnosticCategory::Cooling:         return "cooling";
    case DiagnosticCategory::Network:         return "network";
    case DiagnosticCategory::FirmwareBinding: return "firmware_binding";
    case DiagnosticCategory::Simulation:      return "simulation";
    case DiagnosticCategory::PhysicalLayout:  return "physical_layout";
    case DiagnosticCategory::Safety:             return "safety";
    case DiagnosticCategory::Manufacturing:      return "manufacturing";
    case DiagnosticCategory::ComponentRegistry:  return "component_registry";
  }
  return "unknown";
}

} // namespace nexussim::diagnostics
