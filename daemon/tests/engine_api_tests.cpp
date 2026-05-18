// Tests for the engine APIs added in MVP step (Diagnostics, HardwareGraph,
// PhysicalLayout, ElectricalPower, Project).

#include <cassert>
#include <cmath>
#include <filesystem>
#include <string>
#include <system_error>

#include <nexussim/diagnostics/Diagnostic.hpp>
#include <nexussim/diagnostics/DiagnosticsEngine.hpp>
#include <nexussim/electrical/ElectricalPowerEngine.hpp>
#include <nexussim/graph/HardwareGraphEngine.hpp>
#include <nexussim/physical/PhysicalLayoutEngine.hpp>
#include <nexussim/project/ProjectEngine.hpp>

namespace {

using nexussim::core::EngineState;
using nexussim::diagnostics::Diagnostic;
using nexussim::diagnostics::DiagnosticCategory;
using nexussim::diagnostics::DiagnosticSeverity;
using nexussim::diagnostics::DiagnosticsEngine;
using nexussim::electrical::ElectricalPowerEngine;
using nexussim::electrical::NodeElectrical;
using nexussim::graph::ConnectionType;
using nexussim::graph::HardwareConnection;
using nexussim::graph::HardwareGraphEngine;
using nexussim::graph::HardwareNode;
using nexussim::physical::ComponentRole;
using nexussim::physical::Layer;
using nexussim::physical::PhysicalLayoutEngine;
using nexussim::physical::Placement;
using nexussim::physical::Zone;
using nexussim::project::ProjectEngine;

Diagnostic makeDiag(const std::string& id, DiagnosticSeverity sev,
                    const std::string& ruleId = "rule.test") {
  Diagnostic d{};
  d.id = id;
  d.severity = sev;
  d.category = DiagnosticCategory::Power;
  d.message = "msg";
  d.ruleId = ruleId;
  return d;
}

// ---------------- DiagnosticsEngine ----------------

void testDiagnosticsAddDeduplicates() {
  DiagnosticsEngine engine;
  engine.add(makeDiag("p-1", DiagnosticSeverity::Warning));
  engine.add(makeDiag("p-1", DiagnosticSeverity::Error));
  assert(engine.count() == 1);
  const auto found = engine.findById("p-1");
  assert(found.has_value());
  // add() ignores duplicates so the first severity wins.
  assert(found->severity == DiagnosticSeverity::Warning);
}

void testDiagnosticsReportUpserts() {
  DiagnosticsEngine engine;
  engine.report(makeDiag("p-2", DiagnosticSeverity::Warning));
  engine.report(makeDiag("p-2", DiagnosticSeverity::Error));
  assert(engine.count() == 1);
  const auto found = engine.findById("p-2");
  assert(found.has_value());
  assert(found->severity == DiagnosticSeverity::Error);
}

void testDiagnosticsFiltering() {
  DiagnosticsEngine engine;
  engine.add(makeDiag("a", DiagnosticSeverity::Error));
  engine.add(makeDiag("b", DiagnosticSeverity::Warning));
  engine.add(makeDiag("c", DiagnosticSeverity::Warning));

  assert(engine.countBySeverity(DiagnosticSeverity::Error) == 1);
  assert(engine.countBySeverity(DiagnosticSeverity::Warning) == 2);
  assert(engine.bySeverity(DiagnosticSeverity::Warning).size() == 2);
  assert(engine.byCategory(DiagnosticCategory::Power).size() == 3);
  assert(engine.hasErrors());
}

void testDiagnosticsClearByRule() {
  DiagnosticsEngine engine;
  engine.add(makeDiag("a", DiagnosticSeverity::Warning, "rule.alpha"));
  engine.add(makeDiag("b", DiagnosticSeverity::Warning, "rule.beta"));
  engine.clearByRule("rule.alpha");
  assert(engine.count() == 1);
  assert(engine.findById("b").has_value());
  engine.clear();
  assert(engine.count() == 0);
  assert(!engine.hasErrors());
}

void testDiagnosticsEngineStatus() {
  DiagnosticsEngine engine;
  assert(engine.status().state == EngineState::Ready);
}

// ---------------- HardwareGraphEngine ----------------

void testGraphAddRejectsDuplicates() {
  HardwareGraphEngine g;
  HardwareNode n{"esp32_1", "board.esp32.devkit", "Main MCU"};
  assert(g.addNode(n));
  assert(!g.addNode(n));
  assert(g.nodeCount() == 1);
  assert(!g.addNode(HardwareNode{"", "x", "x"}));
}

void testGraphRemoveNodeRemovesConnections() {
  HardwareGraphEngine g;
  g.addNode({"a", "comp.a", ""});
  g.addNode({"b", "comp.b", ""});
  g.addConnection({"w1", "a", "1", "b", "2", ConnectionType::Wire});
  g.addConnection({"w2", "a", "3", "b", "4", ConnectionType::Ground});
  assert(g.connectionCount() == 2);
  assert(g.removeNode("a"));
  assert(g.connectionCount() == 0);
}

void testGraphConnectionsForNodeAndGround() {
  HardwareGraphEngine g;
  g.addNode({"a", "comp.a", ""});
  g.addNode({"b", "comp.b", ""});
  g.addConnection({"w1", "a", "1", "b", "2", ConnectionType::Wire});
  g.addConnection({"g1", "a", "", "b", "", ConnectionType::Ground});
  assert(g.connectionsForNode("a").size() == 2);
  assert(g.hasCommonGround());
}

// ---------------- PhysicalLayoutEngine ----------------

void testPhysicalLayoutBatteryWarning() {
  PhysicalLayoutEngine layout;
  layout.addZone({"upper", "Upper", "", Layer::Top});
  Placement p{};
  p.id = "place_bat";
  p.componentInstanceId = "battery_1";
  p.zoneId = "upper";
  p.role = ComponentRole::Battery;
  layout.addPlacement(p);

  const auto diagnostics = layout.validate();
  assert(diagnostics.size() == 1);
  assert(diagnostics[0].severity == DiagnosticSeverity::Warning);
  assert(diagnostics[0].ruleId == "physical_layout.battery_placement");
  assert(diagnostics[0].category == DiagnosticCategory::PhysicalLayout);
}

void testPhysicalLayoutBatteryHappyPath() {
  PhysicalLayoutEngine layout;
  layout.addZone({"base", "Base", "", Layer::Bottom});
  Placement p{};
  p.id = "place_bat";
  p.componentInstanceId = "battery_1";
  p.zoneId = "base";
  p.role = ComponentRole::Battery;
  layout.addPlacement(p);
  assert(layout.validate().empty());
}

void testPhysicalLayoutBatteryUnknownZone() {
  PhysicalLayoutEngine layout;
  Placement p{};
  p.id = "place_bat";
  p.componentInstanceId = "battery_1";
  p.zoneId = "nonexistent";
  p.role = ComponentRole::Battery;
  layout.addPlacement(p);

  const auto diagnostics = layout.validate();
  assert(diagnostics.size() == 1);
  assert(diagnostics[0].severity == DiagnosticSeverity::Error);
}

// ---------------- ElectricalPowerEngine ----------------

void testElectricalFormulas() {
  assert(std::abs(ElectricalPowerEngine::power(5.0, 0.1) - 0.5) < 1e-9);
  assert(std::abs(ElectricalPowerEngine::linearRegulatorLoss(12.0, 5.0, 0.5) -
                  3.5) < 1e-9);
  assert(ElectricalPowerEngine::linearRegulatorLoss(3.3, 5.0, 1.0) == 0.0);
}

void testElectricalLogicVoltageMismatchEsp32Hcsr04() {
  HardwareGraphEngine g;
  g.addNode({"esp32_1", "board.esp32.devkit", "ESP32"});
  g.addNode({"hcsr04_1", "sensor.hcsr04.generic", "Ultrasonic"});
  g.addConnection({"w_echo", "hcsr04_1", "ECHO", "esp32_1", "GPIO18",
                   ConnectionType::Wire});
  g.addConnection({"g_main", "hcsr04_1", "", "esp32_1", "", ConnectionType::Ground});

  ElectricalPowerEngine e;
  NodeElectrical hc{};
  hc.nodeId = "hcsr04_1";
  hc.signalOutputVolts = 5.0;
  hc.signalInputToleranceVolts = 0.0;
  e.setNodeElectrical(hc);

  NodeElectrical esp{};
  esp.nodeId = "esp32_1";
  esp.signalOutputVolts = 3.3;
  esp.signalInputToleranceVolts = 3.3;
  e.setNodeElectrical(esp);

  const auto diagnostics = e.validate(g);
  assert(diagnostics.size() == 1);
  assert(diagnostics[0].ruleId == "electrical.logic_voltage_mismatch");
  assert(diagnostics[0].severity == DiagnosticSeverity::Warning);
  // Affected entities surfaced for the Problems Panel.
  assert(diagnostics[0].affectedConnections.size() == 1);
  assert(diagnostics[0].affectedConnections[0] == "w_echo");
}

void testElectricalLogicVoltageNoMismatchWhenWithinTolerance() {
  HardwareGraphEngine g;
  g.addNode({"a", "comp.a", ""});
  g.addNode({"b", "comp.b", ""});
  g.addConnection({"w1", "a", "out", "b", "in", ConnectionType::Wire});
  g.addConnection({"g1", "a", "", "b", "", ConnectionType::Ground});

  ElectricalPowerEngine e;
  e.setNodeElectrical({"a", 3.3, 0.0});
  e.setNodeElectrical({"b", 0.0, 3.3});

  // No mismatch should be reported; the only diagnostic should be 0 since
  // ground exists and voltages match.
  assert(e.validate(g).empty());
}

void testElectricalCommonGroundMissing() {
  HardwareGraphEngine g;
  g.addNode({"a", "comp.a", ""});
  g.addNode({"b", "comp.b", ""});
  g.addConnection({"w1", "a", "out", "b", "in", ConnectionType::Wire});

  ElectricalPowerEngine e;
  const auto diagnostics = e.validate(g);
  assert(diagnostics.size() == 1);
  assert(diagnostics[0].ruleId == "electrical.common_ground_missing");
  assert(diagnostics[0].severity == DiagnosticSeverity::Error);
}

void testElectricalCommonGroundNotReportedWithoutWires() {
  HardwareGraphEngine g;
  g.addNode({"a", "comp.a", ""});
  ElectricalPowerEngine e;
  assert(e.validate(g).empty());
}

// ---------------- ProjectEngine ----------------

void testProjectEngineSanitizeName() {
  assert(ProjectEngine::sanitizeProjectName("  Test  ") == "Test");
  assert(ProjectEngine::sanitizeProjectName("") == "");
  const std::string long_name(250, 'a');
  assert(ProjectEngine::sanitizeProjectName(long_name).size() == 200);
}

void testProjectEngineResolvePathsRejectsEmpty() {
  ProjectEngine engine;
  const auto r = engine.resolveProjectPaths("");
  assert(r.isErr());
  assert(r.error().code == "INVALID_PROJECT_DIRECTORY");
}

void testProjectEngineResolvePathsLayout() {
  ProjectEngine engine;
  const auto r = engine.resolveProjectPaths("./_test_resolve");
  assert(r.isOk());
  const auto& ws = r.value();
  assert(ws.manifestPath.filename() == "nexus.project.json");
  assert(ws.hardwareDir.filename() == "hardware");
  assert(ws.cacheDir.parent_path().filename() == ".nexussim");
}

void testProjectEngineEnsureWorkspaceDirs() {
  ProjectEngine engine;
  const auto tempBase =
      std::filesystem::temp_directory_path() / "nexussim-engine-api-test";
  std::error_code ec;
  std::filesystem::remove_all(tempBase, ec);

  const auto r = engine.resolveProjectPaths(tempBase.string());
  assert(r.isOk());
  const auto& ws = r.value();
  const auto ensured = engine.ensureWorkspaceDirs(ws);
  assert(ensured.isOk());
  assert(std::filesystem::exists(ws.hardwareDir));
  assert(std::filesystem::exists(ws.physicalDir));
  assert(std::filesystem::exists(ws.firmwareDir));
  assert(std::filesystem::exists(ws.simulationDir));
  assert(std::filesystem::exists(ws.componentsDir));
  assert(std::filesystem::exists(ws.logsDir));
  assert(std::filesystem::exists(ws.cacheDir));

  // Idempotent.
  assert(engine.ensureWorkspaceDirs(ws).isOk());

  std::filesystem::remove_all(tempBase, ec);
}

void testProjectEngineDefaultManifestIsValid() {
  ProjectEngine engine;
  const auto m = engine.createDefaultManifest("My Robot");
  assert(m.schemaVersion == "0.1.0");
  assert(m.project.name == "My Robot");
  assert(m.project.version == "0.1.0");
  assert(m.defaultScenario == "default");
  assert(!m.project.id.empty());
  assert(!m.project.createdAt.empty());
  assert(!m.project.modifiedAt.empty());
  assert(engine.validateManifest(m).isOk());
}

void testProjectEngineValidationRejectsBadSchema() {
  ProjectEngine engine;
  auto m = engine.createDefaultManifest("Test");
  m.schemaVersion = "not-semver";
  assert(engine.validateManifest(m).isErr());
}

void testProjectEngineValidationRejectsBadId() {
  ProjectEngine engine;
  auto m = engine.createDefaultManifest("Test");
  m.project.id = "Invalid-ID-With-Uppercase";
  assert(engine.validateManifest(m).isErr());
}

void testProjectEngineValidationRejectsEmptyName() {
  ProjectEngine engine;
  auto m = engine.createDefaultManifest("Test");
  m.project.name = "";
  assert(engine.validateManifest(m).isErr());
}

void testProjectEngineUsesCustomId() {
  ProjectEngine engine;
  const auto m = engine.createDefaultManifest("Test", "custom-id");
  assert(m.project.id == "custom-id");
}

} // namespace

int main() {
  testDiagnosticsAddDeduplicates();
  testDiagnosticsReportUpserts();
  testDiagnosticsFiltering();
  testDiagnosticsClearByRule();
  testDiagnosticsEngineStatus();

  testGraphAddRejectsDuplicates();
  testGraphRemoveNodeRemovesConnections();
  testGraphConnectionsForNodeAndGround();

  testPhysicalLayoutBatteryWarning();
  testPhysicalLayoutBatteryHappyPath();
  testPhysicalLayoutBatteryUnknownZone();

  testElectricalFormulas();
  testElectricalLogicVoltageMismatchEsp32Hcsr04();
  testElectricalLogicVoltageNoMismatchWhenWithinTolerance();
  testElectricalCommonGroundMissing();
  testElectricalCommonGroundNotReportedWithoutWires();

  testProjectEngineSanitizeName();
  testProjectEngineResolvePathsRejectsEmpty();
  testProjectEngineResolvePathsLayout();
  testProjectEngineEnsureWorkspaceDirs();
  testProjectEngineDefaultManifestIsValid();
  testProjectEngineValidationRejectsBadSchema();
  testProjectEngineValidationRejectsBadId();
  testProjectEngineValidationRejectsEmptyName();
  testProjectEngineUsesCustomId();

  return 0;
}
