#include <nexussim/power/PowerEngine.hpp>

#include <algorithm>
#include <filesystem>

namespace nexussim::power {

const char* powerDiagnosticSeverityToString(PowerDiagnosticSeverity s) noexcept {
  switch (s) {
    case PowerDiagnosticSeverity::Info:    return "info";
    case PowerDiagnosticSeverity::Warning: return "warning";
    case PowerDiagnosticSeverity::Error:   return "error";
  }
  return "info";
}

PowerEngine::PowerEngine() = default;

PowerEngine::PowerEngine(const registry::ComponentRegistryEngine* registry)
    : registry_(registry) {}

std::string PowerEngine::name() const { return "PowerEngine"; }

core::EngineStatus PowerEngine::status() const {
  return core::EngineStatus{
      .name    = name(),
      .state   = core::EngineState::Ready,
      .version = "0.1.0",
      .message = "PowerEngine ready. "
                 "MVP: rail analysis, current estimation, battery runtime, "
                 "brownout/overload/surge/regulator diagnostics."
  };
}

void PowerEngine::setRegistry(
    const registry::ComponentRegistryEngine* registry) noexcept {
  registry_ = registry;
}

PowerLoadResult PowerEngine::loadProject(const std::filesystem::path& projectRoot) {
  if (projectRoot.empty()) {
    return PowerLoadResult::err("POWER_MISSING_PATH", "Project root path is empty.");
  }

  std::error_code ec;
  if (!std::filesystem::exists(projectRoot, ec)) {
    return PowerLoadResult::err("POWER_PROJECT_NOT_FOUND",
        "Project root does not exist: " + projectRoot.string());
  }

  analysisRan_  = false;
  lastAnalysis_ = {};

  return graph_.load(projectRoot, registry_);
}

PowerAnalysisResult PowerEngine::analyze() {
  lastAnalysis_ = analyzer_.analyze(graph_.sources(), graph_.consumers());
  analysisRan_  = true;
  return lastAnalysis_;
}

PowerValidationResult PowerEngine::validate() {
  if (!analysisRan_) {
    analyze();
  }

  PowerValidationResult result;
  result.diagnostics = validator_.validate(
      graph_.sources(),
      graph_.rails(),
      graph_.consumers(),
      graph_.regulators(),
      graph_.unknownComponents(),
      lastAnalysis_,
      graph_.hasSchematicNets(),
      graph_.hasGroundNet());

  result.valid = std::none_of(result.diagnostics.begin(), result.diagnostics.end(),
      [](const PowerDiagnostic& d) {
        return d.severity == PowerDiagnosticSeverity::Error;
      });

  return result;
}

PowerReport PowerEngine::generateReport() const {
  PowerReport report;
  report.sources    = graph_.sources();
  report.rails      = graph_.rails();
  report.consumers  = graph_.consumers();
  report.regulators = graph_.regulators();

  // Always compute analysis inline for the report so generateReport() is self-contained.
  report.analysis = analyzer_.analyze(graph_.sources(), graph_.consumers());

  report.diagnostics = validator_.validate(
      graph_.sources(),
      graph_.rails(),
      graph_.consumers(),
      graph_.regulators(),
      graph_.unknownComponents(),
      report.analysis,
      graph_.hasSchematicNets(),
      graph_.hasGroundNet());

  return report;
}

} // namespace nexussim::power
