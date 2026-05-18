#pragma once

#include <nexussim/core/EngineStatus.hpp>
#include <nexussim/power/PowerAnalyzer.hpp>
#include <nexussim/power/PowerGraph.hpp>
#include <nexussim/power/PowerTypes.hpp>
#include <nexussim/power/PowerValidator.hpp>
#include <nexussim/registry/ComponentRegistryEngine.hpp>

#include <filesystem>

namespace nexussim::power {

// Authoritative Power Engine for NexusSim.
//
// Analyses project power architecture: voltage rails, regulators, batteries,
// current draw, peak load, brownout risk, motor surge, battery runtime, and
// power-related diagnostics.
//
// Architecture position:
//   ProjectEngine → PowerEngine ← ComponentRegistryEngine
//   ElectricalEngine (schematic.json) → PowerEngine
//                           ↓
//              DiagnosticsEngine / Power Report
//
// Usage:
//   1. loadProject() — reads hardware/schematic.json and builds the power graph.
//   2. analyze()     — compute typical/peak current and runtime estimate.
//   3. validate()    — run all validation rules (calls analyze if not yet done).
//   4. generateReport() — full report: sources, rails, consumers, analysis, diagnostics.
class PowerEngine {
public:
  PowerEngine();
  explicit PowerEngine(const registry::ComponentRegistryEngine* registry);

  core::EngineStatus status() const;
  std::string name() const;

  // Attach or replace the component registry. Does not take ownership.
  void setRegistry(const registry::ComponentRegistryEngine* registry) noexcept;

  // Load project from hardware/schematic.json. Must succeed before analyze/validate.
  PowerLoadResult loadProject(const std::filesystem::path& projectRoot);

  // Compute power analysis: typical/peak current and estimated battery runtime.
  PowerAnalysisResult analyze();

  // Run all validation rules. Calls analyze() if not yet done.
  PowerValidationResult validate();

  // Build and return the complete power report.
  PowerReport generateReport() const;

private:
  PowerGraph    graph_;
  PowerAnalyzer analyzer_;
  PowerValidator validator_;
  PowerAnalysisResult lastAnalysis_;
  bool analysisRan_{false};
  const registry::ComponentRegistryEngine* registry_{nullptr};
};

} // namespace nexussim::power
