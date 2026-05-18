#include <cassert>
#include <string>

#include <nexussim/core/EngineStatus.hpp>
#include <nexussim/diagnostics/DiagnosticsEngine.hpp>
#include <nexussim/electrical/ElectricalPowerEngine.hpp>
#include <nexussim/graph/HardwareGraphEngine.hpp>
#include <nexussim/inference/CodeHardwareInferenceEngine.hpp>
#include <nexussim/physical/PhysicalLayoutEngine.hpp>
#include <nexussim/project/ProjectEngine.hpp>
#include <nexussim/simulation/SimulationRuntimeEngine.hpp>
#include <nexussim/thermal/ThermalCoolingEngine.hpp>
#include <nexussim/toolchain/ToolchainEngine.hpp>

namespace {

template <typename Engine>
void assertEngineSkeleton() {
  Engine engine;

  const std::string n = engine.name();
  assert(!n.empty());

  const auto s = engine.status();
  assert(!s.name.empty());
  assert(s.name == n);
  assert(!s.version.empty());
  assert(!s.message.empty());
  // All engines are registered and reachable; default state is Ready.
  assert(s.state == nexussim::core::EngineState::Ready);
}

void testAllEngineStubs() {
  assertEngineSkeleton<nexussim::project::ProjectEngine>();
  assertEngineSkeleton<nexussim::graph::HardwareGraphEngine>();
  assertEngineSkeleton<nexussim::electrical::ElectricalPowerEngine>();
  assertEngineSkeleton<nexussim::physical::PhysicalLayoutEngine>();
  assertEngineSkeleton<nexussim::thermal::ThermalCoolingEngine>();
  assertEngineSkeleton<nexussim::simulation::SimulationRuntimeEngine>();
  assertEngineSkeleton<nexussim::diagnostics::DiagnosticsEngine>();
  assertEngineSkeleton<nexussim::toolchain::ToolchainEngine>();
  assertEngineSkeleton<nexussim::inference::CodeHardwareInferenceEngine>();
}

void testDiagnosticsEngineHasEmptyDiagnosticsByDefault() {
  nexussim::diagnostics::DiagnosticsEngine engine;
  assert(engine.diagnostics().empty());
}

void testEngineNamesAreUnique() {
  const std::string names[] = {
      nexussim::project::ProjectEngine{}.name(),
      nexussim::graph::HardwareGraphEngine{}.name(),
      nexussim::electrical::ElectricalPowerEngine{}.name(),
      nexussim::physical::PhysicalLayoutEngine{}.name(),
      nexussim::thermal::ThermalCoolingEngine{}.name(),
      nexussim::simulation::SimulationRuntimeEngine{}.name(),
      nexussim::diagnostics::DiagnosticsEngine{}.name(),
      nexussim::toolchain::ToolchainEngine{}.name(),
      nexussim::inference::CodeHardwareInferenceEngine{}.name(),
  };

  for (std::size_t i = 0; i < std::size(names); ++i) {
    for (std::size_t j = i + 1; j < std::size(names); ++j) {
      assert(names[i] != names[j]);
    }
  }
}

} // namespace

int main() {
  testAllEngineStubs();
  testDiagnosticsEngineHasEmptyDiagnosticsByDefault();
  testEngineNamesAreUnique();
  return 0;
}
