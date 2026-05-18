#pragma once

#include <nexussim/core/EngineStatus.hpp>
#include <nexussim/diagnostics/Diagnostic.hpp>

#include <optional>
#include <string>
#include <vector>

namespace nexussim::diagnostics {

// Authoritative Diagnostics / Problems Engine.
//
// Aggregates, deduplicates by id, and exposes diagnostics from all engines
// for the Problems Panel through structured daemon responses.
class DiagnosticsEngine {
public:
  DiagnosticsEngine();

  core::EngineStatus status() const;
  std::string name() const;

  // Mutators. add() ignores duplicates by id; report() upserts so the latest
  // emission wins for a given id (engines re-emit on each validation pass).
  void add(Diagnostic diagnostic);
  void report(Diagnostic diagnostic);
  void clear() noexcept;
  void clearByRule(const std::string& ruleId) noexcept;

  // Accessors.
  const std::vector<Diagnostic>& diagnostics() const noexcept;
  std::size_t count() const noexcept;
  std::size_t countBySeverity(DiagnosticSeverity severity) const noexcept;
  std::vector<Diagnostic> bySeverity(DiagnosticSeverity severity) const;
  std::vector<Diagnostic> byCategory(DiagnosticCategory category) const;
  std::optional<Diagnostic> findById(const std::string& id) const;

  // True if any diagnostic has Error severity. Useful for "block simulation"
  // gating.
  bool hasErrors() const noexcept;

private:
  std::vector<Diagnostic> diagnostics_;
};

} // namespace nexussim::diagnostics
