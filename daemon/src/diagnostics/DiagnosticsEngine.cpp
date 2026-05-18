#include <nexussim/diagnostics/DiagnosticsEngine.hpp>

#include <algorithm>
#include <utility>

namespace nexussim::diagnostics {

DiagnosticsEngine::DiagnosticsEngine() = default;

std::string DiagnosticsEngine::name() const {
  return "DiagnosticsEngine";
}

core::EngineStatus DiagnosticsEngine::status() const {
  return core::EngineStatus{
      .name    = name(),
      .state   = core::EngineState::Ready,
      .version = "0.1.0",
      .message = "Diagnostics Engine ready. Aggregates problems from all engines."
  };
}

void DiagnosticsEngine::add(Diagnostic diagnostic) {
  if (!diagnostic.id.empty()) {
    auto existing = std::find_if(
        diagnostics_.begin(), diagnostics_.end(),
        [&](const Diagnostic& d) { return d.id == diagnostic.id; });
    if (existing != diagnostics_.end()) {
      return;
    }
  }
  diagnostics_.push_back(std::move(diagnostic));
}

void DiagnosticsEngine::report(Diagnostic diagnostic) {
  if (!diagnostic.id.empty()) {
    auto existing = std::find_if(
        diagnostics_.begin(), diagnostics_.end(),
        [&](const Diagnostic& d) { return d.id == diagnostic.id; });
    if (existing != diagnostics_.end()) {
      *existing = std::move(diagnostic);
      return;
    }
  }
  diagnostics_.push_back(std::move(diagnostic));
}

void DiagnosticsEngine::clear() noexcept {
  diagnostics_.clear();
}

void DiagnosticsEngine::clearByRule(const std::string& ruleId) noexcept {
  diagnostics_.erase(
      std::remove_if(diagnostics_.begin(), diagnostics_.end(),
                     [&](const Diagnostic& d) { return d.ruleId == ruleId; }),
      diagnostics_.end());
}

const std::vector<Diagnostic>& DiagnosticsEngine::diagnostics() const noexcept {
  return diagnostics_;
}

std::size_t DiagnosticsEngine::count() const noexcept {
  return diagnostics_.size();
}

std::size_t DiagnosticsEngine::countBySeverity(DiagnosticSeverity severity) const noexcept {
  return static_cast<std::size_t>(std::count_if(
      diagnostics_.begin(), diagnostics_.end(),
      [&](const Diagnostic& d) { return d.severity == severity; }));
}

std::vector<Diagnostic> DiagnosticsEngine::bySeverity(DiagnosticSeverity severity) const {
  std::vector<Diagnostic> out;
  std::copy_if(diagnostics_.begin(), diagnostics_.end(),
               std::back_inserter(out),
               [&](const Diagnostic& d) { return d.severity == severity; });
  return out;
}

std::vector<Diagnostic> DiagnosticsEngine::byCategory(DiagnosticCategory category) const {
  std::vector<Diagnostic> out;
  std::copy_if(diagnostics_.begin(), diagnostics_.end(),
               std::back_inserter(out),
               [&](const Diagnostic& d) { return d.category == category; });
  return out;
}

std::optional<Diagnostic> DiagnosticsEngine::findById(const std::string& id) const {
  auto it = std::find_if(diagnostics_.begin(), diagnostics_.end(),
                         [&](const Diagnostic& d) { return d.id == id; });
  if (it == diagnostics_.end()) {
    return std::nullopt;
  }
  return *it;
}

bool DiagnosticsEngine::hasErrors() const noexcept {
  return countBySeverity(DiagnosticSeverity::Error) > 0;
}

} // namespace nexussim::diagnostics
