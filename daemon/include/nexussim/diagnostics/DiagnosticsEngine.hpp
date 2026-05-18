#pragma once

#include <nexussim/core/EngineStatus.hpp>
#include <nexussim/diagnostics/Diagnostic.hpp>

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace nexussim::diagnostics {

// Authoritative Diagnostics / Problems Engine.
//
// Aggregates, normalizes, deduplicates (by content hash), prioritizes, and
// persists diagnostics from all engines for the Problems Panel.
class DiagnosticsEngine {
public:
  DiagnosticsEngine();

  core::EngineStatus status() const;
  std::string name() const;

  // Project persistence — load from / save to simulation/diagnostics.json.
  DiagnosticsLoadResult loadProject(const std::filesystem::path& projectRoot);
  DiagnosticSaveResult  save(const std::filesystem::path& projectRoot);

  // Normalized add: fills missing ruleId/sourceEngine/id/createdAt, then
  // content-deduplicates by hash(sourceEngine:ruleId:message).
  DiagnosticAddResult addDiagnostic(Diagnostic diagnostic);
  std::size_t         addDiagnostics(std::vector<Diagnostic> diagnostics);

  // Legacy mutators — backward compatible.
  // add() ignores duplicates by id; report() upserts (latest emission wins).
  void add(Diagnostic diagnostic);
  void report(Diagnostic diagnostic);
  void clear() noexcept;
  void clearByRule(const std::string& ruleId) noexcept;

  // Remove all diagnostics from a specific source engine.
  DiagnosticClearResult clearBySource(const std::string& sourceEngine) noexcept;

  // Raw accessors (insertion order).
  const std::vector<Diagnostic>& diagnostics() const noexcept;
  std::size_t count() const noexcept;
  std::size_t countBySeverity(DiagnosticSeverity severity) const noexcept;
  std::vector<Diagnostic> bySeverity(DiagnosticSeverity severity) const;
  std::vector<Diagnostic> byCategory(DiagnosticCategory category) const;
  std::optional<Diagnostic> findById(const std::string& id) const;

  // Severity-sorted results: Fatal → Error → Warning → Info → Hint.
  std::vector<Diagnostic> listAll() const;
  std::vector<Diagnostic> listBySeverity(DiagnosticSeverity severity) const;

  DiagnosticSummary summarize() const noexcept;

  // True if any diagnostic has Fatal or Error severity.
  bool hasErrors() const noexcept;

private:
  std::vector<Diagnostic> diagnostics_;

  static std::string generateId(const std::string& sourceEngine,
                                const std::string& ruleId,
                                const std::string& message);
  static std::string nowIso8601();
  static int severityPriority(DiagnosticSeverity s) noexcept;
  Diagnostic normalize(Diagnostic d) const;
};

} // namespace nexussim::diagnostics
