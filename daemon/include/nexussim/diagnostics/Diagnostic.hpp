#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace nexussim::diagnostics {

enum class DiagnosticSeverity {
  Fatal,    // System-level — simulation must be blocked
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
  std::string sourceEngine;
  std::string createdAt;
};

struct DiagnosticSummary {
  std::size_t total{0};
  std::size_t fatal{0};
  std::size_t errors{0};
  std::size_t warnings{0};
  std::size_t infos{0};
  std::size_t hints{0};
  bool hasBlockers{false};  // true if fatal > 0 || errors > 0
};

struct DiagnosticsLoadResult {
  bool success{false};
  std::string errorCode;
  std::string errorMessage;
  std::size_t loadedCount{0};
};

struct DiagnosticAddResult {
  bool added{false};        // false if content-deduplicated
  std::string assignedId;
};

struct DiagnosticClearResult {
  std::size_t removed{0};
};

struct DiagnosticSaveResult {
  bool success{false};
  std::string errorCode;
  std::string errorMessage;
  std::filesystem::path savedPath;
};

const char* diagnosticSeverityToString(DiagnosticSeverity severity) noexcept;
const char* diagnosticCategoryToString(DiagnosticCategory category) noexcept;

} // namespace nexussim::diagnostics
