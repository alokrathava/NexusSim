// PowerEngine tests.
//
// Exercises PowerGraph, PowerAnalyzer, PowerValidator, and the public
// PowerEngine API. All I/O uses real temp directories; no hard-coded paths.
// Each test is self-contained via TempGuard.

#include <algorithm>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <string>

#include <nexussim/power/PowerEngine.hpp>
#include <nexussim/registry/ComponentRegistryEngine.hpp>

namespace {

namespace fs = std::filesystem;
using nexussim::power::PowerDiagnosticSeverity;
using nexussim::power::PowerEngine;
using nexussim::registry::ComponentRegistryEngine;

// ── Component JSON fixtures ───────────────────────────────────────────────────

// 7.4V LiPo battery — 2200 mAh, 10 A max discharge.
// powerConsumption field repurposed as capacity in mAh.
const std::string kBatteryJson{R"({
  "id": "power.battery.lipo2s",
  "name": "7.4V 2200mAh 2S LiPo",
  "category": "Power/Battery",
  "description": "2S LiPo battery",
  "simulationLevel": "functional",
  "tags": ["battery", "power-source", "lipo"],
  "pins": [],
  "electrical": {
    "operatingVoltage": 7.4,
    "maxCurrent": 10.0,
    "powerConsumption": 2200.0
  },
  "physical": {},
  "thermal": {},
  "validation": {"status": "official", "issues": []}
})"};

// Battery with very low discharge rating (0.5 A) — used for brownout tests.
const std::string kWeakBatteryJson{R"({
  "id": "power.battery.weak",
  "name": "Weak Battery",
  "category": "Power/Battery",
  "description": "Low-discharge battery",
  "simulationLevel": "functional",
  "tags": ["battery"],
  "pins": [],
  "electrical": {
    "operatingVoltage": 7.4,
    "maxCurrent": 0.5,
    "powerConsumption": 500.0
  },
  "physical": {},
  "thermal": {},
  "validation": {"status": "official", "issues": []}
})"};

// 5 V, 3 A buck converter.
const std::string kBuckJson{R"({
  "id": "power.buck.5v3a",
  "name": "5V 3A Buck Converter",
  "category": "Power/BuckConverter",
  "description": "Step-down DC-DC converter",
  "simulationLevel": "functional",
  "tags": ["buck", "buck-converter", "regulator"],
  "pins": [],
  "electrical": {
    "operatingVoltage": 5.0,
    "maxCurrent": 3.0
  },
  "physical": {},
  "thermal": {},
  "validation": {"status": "official", "issues": []}
})"};

// Small buck — only 0.5 A max, for overload test.
const std::string kSmallBuckJson{R"({
  "id": "power.buck.5v05a",
  "name": "5V 0.5A Buck Converter",
  "category": "Power/BuckConverter",
  "description": "Low-current step-down converter",
  "simulationLevel": "functional",
  "tags": ["buck", "buck-converter"],
  "pins": [],
  "electrical": {
    "operatingVoltage": 5.0,
    "maxCurrent": 0.5
  },
  "physical": {},
  "thermal": {},
  "validation": {"status": "official", "issues": []}
})"};

// ESP32 DevKit — 3.3 V, 0.1 A typical, 0.5 A peak.
const std::string kEsp32Json{R"({
  "id": "board.esp32.devkit",
  "name": "ESP32 DevKit",
  "category": "Boards/Microcontroller/ESP32",
  "description": "ESP32 dev board",
  "simulationLevel": "functional",
  "tags": ["microcontroller", "esp32", "mcu"],
  "pins": [],
  "electrical": {
    "operatingVoltage": 3.3,
    "maxCurrent": 0.5,
    "quiescentCurrent": 0.1,
    "peakCurrent": 0.5
  },
  "physical": {},
  "thermal": {},
  "validation": {"status": "official", "issues": []}
})"};

// DC Motor — 5 V, 0.3 A typical, 5 A peak (stall).
const std::string kMotorJson{R"({
  "id": "actuator.motor.dc5v",
  "name": "DC Motor 5V",
  "category": "Actuators/Motor/DC",
  "description": "Generic 5V DC motor",
  "simulationLevel": "functional",
  "tags": ["motor", "dc-motor", "actuator"],
  "pins": [],
  "electrical": {
    "operatingVoltage": 5.0,
    "maxCurrent": 2.0,
    "quiescentCurrent": 0.3,
    "peakCurrent": 5.0
  },
  "physical": {},
  "thermal": {},
  "validation": {"status": "official", "issues": []}
})"};

// L298N motor driver — classifies as motor driver, not as bare consumer.
const std::string kMotorDriverJson{R"({
  "id": "electronics.motordriver.l298n",
  "name": "L298N Motor Driver",
  "category": "Electronics/MotorDriver",
  "description": "H-bridge motor driver",
  "simulationLevel": "functional",
  "tags": ["motor-driver", "h-bridge"],
  "pins": [],
  "electrical": {
    "operatingVoltage": 5.0,
    "maxCurrent": 2.0
  },
  "physical": {},
  "thermal": {},
  "validation": {"status": "official", "issues": []}
})"};

// ── Helpers ───────────────────────────────────────────────────────────────────

struct TempGuard {
  fs::path path;
  ~TempGuard() {
    std::error_code ec;
    fs::remove_all(path, ec);
  }
};

fs::path makeProject(const std::string& label) {
  const auto root = fs::temp_directory_path() / ("nexussim-power-" + label);
  fs::create_directories(root / "hardware");
  return root;
}

void writeFile(const fs::path& p, const std::string& content) {
  std::ofstream f(p);
  f << content;
}

// Build a registry with the given JSON objects joined as an array.
ComponentRegistryEngine makeRegistry(const std::vector<std::string>& jsons) {
  const auto tmp = fs::temp_directory_path() / "nexussim-power-reg-tmp.json";
  std::string arr = "[";
  for (std::size_t i = 0; i < jsons.size(); ++i) {
    arr += jsons[i];
    if (i + 1 < jsons.size()) arr += ",";
  }
  arr += "]";
  writeFile(tmp, arr);
  ComponentRegistryEngine reg;
  reg.loadFromFile(tmp);
  std::error_code ec;
  fs::remove(tmp, ec);
  return reg;
}

// ── Tests ─────────────────────────────────────────────────────────────────────

// 1. Empty project (no schematic.json) — no crash, no errors.
void testEmptyProject() {
  const auto root = makeProject("empty");
  TempGuard guard{root};

  PowerEngine engine;
  assert(engine.loadProject(root).success);

  const auto vr = engine.validate();
  // No components → no errors from missing-source rule (rule only fires with consumers).
  assert(std::none_of(vr.diagnostics.begin(), vr.diagnostics.end(),
      [](const auto& d) { return d.severity == PowerDiagnosticSeverity::Error; }));
}

// 2. Battery + buck converter → both produce rails; sources list contains battery.
void testBatteryBuckCreatesRails() {
  const auto root = makeProject("battery-buck");
  TempGuard guard{root};

  const auto reg = makeRegistry({kBatteryJson, kBuckJson});
  PowerEngine engine(&reg);

  writeFile(root / "hardware" / "schematic.json", R"({
    "schemaVersion": "1.0.0",
    "components": [
      {"instanceId": "bat-1", "componentId": "power.battery.lipo2s", "displayName": "Main Battery"},
      {"instanceId": "buck-1","componentId": "power.buck.5v3a", "displayName": "5V Rail"}
    ],
    "nets": []
  })");

  assert(engine.loadProject(root).success);
  const auto report = engine.generateReport();

  assert(report.sources.size() == 1);
  assert(report.sources[0].instanceId == "bat-1");
  assert(report.sources[0].battery.has_value());
  // Battery rail + buck rail = 2 rails.
  assert(report.rails.size() == 2);
  assert(report.regulators.size() == 1);
}

// 3. Components present but no power source → POWER_MISSING_SOURCE error.
void testMissingPowerSource() {
  const auto root = makeProject("missing-source");
  TempGuard guard{root};

  const auto reg = makeRegistry({kEsp32Json});
  PowerEngine engine(&reg);

  writeFile(root / "hardware" / "schematic.json", R"({
    "schemaVersion": "1.0.0",
    "components": [
      {"instanceId": "esp32-1", "componentId": "board.esp32.devkit", "displayName": "MCU"}
    ],
    "nets": []
  })");

  assert(engine.loadProject(root).success);
  const auto vr = engine.validate();
  const bool found = std::any_of(vr.diagnostics.begin(), vr.diagnostics.end(),
      [](const auto& d) { return d.code == "POWER_MISSING_SOURCE"; });
  assert(found);
}

// 4. Battery (7.4 V), ESP32 (3.3 V), no regulator → POWER_MISSING_REGULATOR.
void testMissingRegulator() {
  const auto root = makeProject("missing-reg");
  TempGuard guard{root};

  const auto reg = makeRegistry({kBatteryJson, kEsp32Json});
  PowerEngine engine(&reg);

  writeFile(root / "hardware" / "schematic.json", R"({
    "schemaVersion": "1.0.0",
    "components": [
      {"instanceId": "bat-1",   "componentId": "power.battery.lipo2s",  "displayName": "Battery"},
      {"instanceId": "esp32-1", "componentId": "board.esp32.devkit", "displayName": "MCU"}
    ],
    "nets": []
  })");

  assert(engine.loadProject(root).success);
  const auto vr = engine.validate();
  const bool found = std::any_of(vr.diagnostics.begin(), vr.diagnostics.end(),
      [](const auto& d) { return d.code == "POWER_MISSING_REGULATOR"; });
  assert(found);
}

// 5. Small buck (0.5 A) + 3 motors (5 A peak each) → POWER_RAIL_OVERLOAD error.
void testRailOverload() {
  const auto root = makeProject("rail-overload");
  TempGuard guard{root};

  const auto reg = makeRegistry({kBatteryJson, kSmallBuckJson, kMotorJson});
  PowerEngine engine(&reg);

  writeFile(root / "hardware" / "schematic.json", R"({
    "schemaVersion": "1.0.0",
    "components": [
      {"instanceId": "bat-1",   "componentId": "power.battery.lipo2s", "displayName": "Battery"},
      {"instanceId": "buck-1",  "componentId": "power.buck.5v05a",     "displayName": "Buck"},
      {"instanceId": "motor-1", "componentId": "actuator.motor.dc5v",  "displayName": "Motor A"},
      {"instanceId": "motor-2", "componentId": "actuator.motor.dc5v",  "displayName": "Motor B"},
      {"instanceId": "motor-3", "componentId": "actuator.motor.dc5v",  "displayName": "Motor C"}
    ],
    "nets": []
  })");

  assert(engine.loadProject(root).success);
  const auto vr = engine.validate();
  const bool found = std::any_of(vr.diagnostics.begin(), vr.diagnostics.end(),
      [](const auto& d) {
        return d.code == "POWER_RAIL_OVERLOAD" &&
               d.severity == PowerDiagnosticSeverity::Error;
      });
  assert(found);
}

// 6. Motor component → POWER_MOTOR_SURGE_RISK warning.
void testMotorSurgeRisk() {
  const auto root = makeProject("motor-surge");
  TempGuard guard{root};

  const auto reg = makeRegistry({kBatteryJson, kMotorJson});
  PowerEngine engine(&reg);

  writeFile(root / "hardware" / "schematic.json", R"({
    "schemaVersion": "1.0.0",
    "components": [
      {"instanceId": "bat-1",   "componentId": "power.battery.lipo2s", "displayName": "Battery"},
      {"instanceId": "motor-1", "componentId": "actuator.motor.dc5v",  "displayName": "Motor"}
    ],
    "nets": []
  })");

  assert(engine.loadProject(root).success);
  const auto vr = engine.validate();
  const bool found = std::any_of(vr.diagnostics.begin(), vr.diagnostics.end(),
      [](const auto& d) { return d.code == "POWER_MOTOR_SURGE_RISK"; });
  assert(found);
}

// 7. ESP32 + motor, no motor driver → POWER_MCU_PIN_OVERLOAD warning.
void testMcuPinOverload() {
  const auto root = makeProject("mcu-overload");
  TempGuard guard{root};

  const auto reg = makeRegistry({kBatteryJson, kEsp32Json, kMotorJson});
  PowerEngine engine(&reg);

  writeFile(root / "hardware" / "schematic.json", R"({
    "schemaVersion": "1.0.0",
    "components": [
      {"instanceId": "bat-1",   "componentId": "power.battery.lipo2s", "displayName": "Battery"},
      {"instanceId": "esp32-1", "componentId": "board.esp32.devkit",   "displayName": "MCU"},
      {"instanceId": "motor-1", "componentId": "actuator.motor.dc5v",  "displayName": "Motor"}
    ],
    "nets": []
  })");

  assert(engine.loadProject(root).success);
  const auto vr = engine.validate();
  const bool found = std::any_of(vr.diagnostics.begin(), vr.diagnostics.end(),
      [](const auto& d) { return d.code == "POWER_MCU_PIN_OVERLOAD"; });
  assert(found);
}

// 7b. With motor driver present → no POWER_MCU_PIN_OVERLOAD.
void testMcuPinOverloadClearedByDriver() {
  const auto root = makeProject("mcu-driver-ok");
  TempGuard guard{root};

  const auto reg = makeRegistry({kBatteryJson, kEsp32Json, kMotorJson, kMotorDriverJson});
  PowerEngine engine(&reg);

  writeFile(root / "hardware" / "schematic.json", R"({
    "schemaVersion": "1.0.0",
    "components": [
      {"instanceId": "bat-1",    "componentId": "power.battery.lipo2s",        "displayName": "Battery"},
      {"instanceId": "esp32-1",  "componentId": "board.esp32.devkit",           "displayName": "MCU"},
      {"instanceId": "motor-1",  "componentId": "actuator.motor.dc5v",          "displayName": "Motor"},
      {"instanceId": "driver-1", "componentId": "electronics.motordriver.l298n","displayName": "Driver"}
    ],
    "nets": []
  })");

  assert(engine.loadProject(root).success);
  const auto vr = engine.validate();
  const bool found = std::any_of(vr.diagnostics.begin(), vr.diagnostics.end(),
      [](const auto& d) { return d.code == "POWER_MCU_PIN_OVERLOAD"; });
  assert(!found);
}

// 8. Runtime estimate: 2200 mAh battery, ESP32 at 0.1 A → ~1320 minutes.
void testRuntimeEstimate() {
  const auto root = makeProject("runtime");
  TempGuard guard{root};

  const auto reg = makeRegistry({kBatteryJson, kEsp32Json, kBuckJson});
  PowerEngine engine(&reg);

  writeFile(root / "hardware" / "schematic.json", R"({
    "schemaVersion": "1.0.0",
    "components": [
      {"instanceId": "bat-1",   "componentId": "power.battery.lipo2s", "displayName": "Battery"},
      {"instanceId": "buck-1",  "componentId": "power.buck.5v3a",      "displayName": "Buck"},
      {"instanceId": "esp32-1", "componentId": "board.esp32.devkit",   "displayName": "MCU"}
    ],
    "nets": []
  })");

  assert(engine.loadProject(root).success);
  const auto analysis = engine.analyze();

  // ESP32 quiescentCurrent = 0.1 A, so typicalCurrentA = 0.1.
  // runtime = (2200 / 1000 / 0.1) * 60 = 1320 minutes.
  assert(analysis.typicalCurrentA > 0.0);
  assert(analysis.estimatedRuntimeMinutes > 1000.0);
  assert(analysis.estimatedRuntimeMinutes < 2000.0);
}

// 9. Weak battery (0.5 A max), motor peak 5 A → POWER_BROWNOUT_RISK error.
void testBrownoutRisk() {
  const auto root = makeProject("brownout");
  TempGuard guard{root};

  const auto reg = makeRegistry({kWeakBatteryJson, kMotorJson});
  PowerEngine engine(&reg);

  writeFile(root / "hardware" / "schematic.json", R"({
    "schemaVersion": "1.0.0",
    "components": [
      {"instanceId": "bat-1",   "componentId": "power.battery.weak",  "displayName": "Battery"},
      {"instanceId": "motor-1", "componentId": "actuator.motor.dc5v", "displayName": "Motor"}
    ],
    "nets": []
  })");

  assert(engine.loadProject(root).success);
  const auto vr = engine.validate();
  const bool found = std::any_of(vr.diagnostics.begin(), vr.diagnostics.end(),
      [](const auto& d) {
        return d.code == "POWER_BROWNOUT_RISK" &&
               d.severity == PowerDiagnosticSeverity::Error;
      });
  assert(found);
}

// 10. Schematic has signal nets but no ground net → POWER_COMMON_GROUND_MISSING error.
void testCommonGroundMissing() {
  const auto root = makeProject("no-ground");
  TempGuard guard{root};

  const auto reg = makeRegistry({kBatteryJson, kEsp32Json, kBuckJson});
  PowerEngine engine(&reg);

  writeFile(root / "hardware" / "schematic.json", R"({
    "schemaVersion": "1.0.0",
    "components": [
      {"instanceId": "bat-1",   "componentId": "power.battery.lipo2s", "displayName": "Battery"},
      {"instanceId": "esp32-1", "componentId": "board.esp32.devkit",   "displayName": "MCU"}
    ],
    "nets": [
      {"netId": "net-signal-1", "name": "3V3 Rail", "type": "signal", "connections": []}
    ]
  })");

  assert(engine.loadProject(root).success);
  const auto vr = engine.validate();
  const bool found = std::any_of(vr.diagnostics.begin(), vr.diagnostics.end(),
      [](const auto& d) { return d.code == "POWER_COMMON_GROUND_MISSING"; });
  assert(found);
}

// 11. Component in schematic not found in registry → POWER_UNKNOWN_METADATA warning.
void testUnknownComponentMetadata() {
  const auto root = makeProject("unknown-comp");
  TempGuard guard{root};

  // Registry is empty — no components loaded.
  ComponentRegistryEngine reg;
  PowerEngine engine(&reg);

  writeFile(root / "hardware" / "schematic.json", R"({
    "schemaVersion": "1.0.0",
    "components": [
      {"instanceId": "ghost-1", "componentId": "sensor.ghost.xyz", "displayName": "Unknown"}
    ],
    "nets": []
  })");

  assert(engine.loadProject(root).success);
  const auto vr = engine.validate();
  const bool found = std::any_of(vr.diagnostics.begin(), vr.diagnostics.end(),
      [](const auto& d) { return d.code == "POWER_UNKNOWN_METADATA"; });
  assert(found);
}

// 12. generateReport() returns a valid report with correct schema version.
void testGenerateReport() {
  const auto root = makeProject("report");
  TempGuard guard{root};

  const auto reg = makeRegistry({kBatteryJson, kBuckJson, kEsp32Json});
  PowerEngine engine(&reg);

  writeFile(root / "hardware" / "schematic.json", R"({
    "schemaVersion": "1.0.0",
    "components": [
      {"instanceId": "bat-1",   "componentId": "power.battery.lipo2s", "displayName": "Battery"},
      {"instanceId": "buck-1",  "componentId": "power.buck.5v3a",      "displayName": "Buck"},
      {"instanceId": "esp32-1", "componentId": "board.esp32.devkit",   "displayName": "MCU"}
    ],
    "nets": [
      {"netId": "net-gnd", "name": "GND", "type": "ground", "connections": []}
    ]
  })");

  assert(engine.loadProject(root).success);
  engine.analyze();
  const auto report = engine.generateReport();

  assert(report.schemaVersion == "1.0.0");
  assert(report.sources.size() == 1);
  assert(report.rails.size() == 2);    // battery rail + buck rail
  assert(report.consumers.size() == 1); // ESP32
  assert(report.regulators.size() == 1); // buck converter
  assert(report.analysis.typicalCurrentA >= 0.0);
  assert(report.analysis.estimatedRuntimeMinutes > 0.0);
}

} // namespace

int main() {
  testEmptyProject();
  testBatteryBuckCreatesRails();
  testMissingPowerSource();
  testMissingRegulator();
  testRailOverload();
  testMotorSurgeRisk();
  testMcuPinOverload();
  testMcuPinOverloadClearedByDriver();
  testRuntimeEstimate();
  testBrownoutRisk();
  testCommonGroundMissing();
  testUnknownComponentMetadata();
  testGenerateReport();
  return 0;
}
