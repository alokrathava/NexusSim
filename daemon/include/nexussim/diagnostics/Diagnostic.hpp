#pragma once

#include <string>
#include <vector>

namespace nexussim::diagnostics {

enum class DiagnosticSeverity {
  Error,
  Warning,
  Info,
  Hint
};

enum class DiagnosticCategory {
  Code,
  Build,
  Board,
  Pin,
  Wiring,
  Protocol,
  Power,
  Battery,
  Current,
  Thermal,
  Cooling,
  Network,
  FirmwareBinding,
  Simulation,
  PhysicalLayout,
  Safety,
  Manufacturing,
  ComponentRegistry
};

struct Diagnostic {
  std::string id;
  DiagnosticSeverity severity{DiagnosticSeverity::Info};
  DiagnosticCategory category{DiagnosticCategory::Code};
  std::string message;
  std::string reason;
  std::string suggestedFix;
  std::vector<std::string> affectedNodes;
  std::vector<std::string> affectedConnections;
  std::vector<std::string> affectedFiles;
  std::string ruleId;
};

const char* diagnosticSeverityToString(DiagnosticSeverity severity) noexcept;
const char* diagnosticCategoryToString(DiagnosticCategory category) noexcept;

} // namespace nexussim::diagnostics
