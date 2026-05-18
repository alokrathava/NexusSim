// ComponentRegistryEngine tests.
// Tests use inline JSON or temp files -- no hard-coded source paths.

#include <cassert>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <nexussim/registry/ComponentRegistryEngine.hpp>

namespace {

using nexussim::diagnostics::DiagnosticSeverity;
using nexussim::registry::ComponentRegistryEngine;
using nexussim::registry::ComponentSearchQuery;

// ---------------------------------------------------------------------------
// JSON fixtures
// ---------------------------------------------------------------------------

const std::string kEsp32Json{R"({
  "id": "board.esp32.devkit",
  "name": "ESP32 DevKit",
  "category": "Boards/Microcontroller/ESP32",
  "description": "ESP32 dev board",
  "simulationLevel": "functional",
  "tags": ["microcontroller", "wifi", "esp32"],
  "pins": [
    { "id": "GPIO18", "name": "GPIO 18", "type": "pwm",    "voltage": 3.3, "maxCurrent": 0.04 },
    { "id": "GND",    "name": "Ground",  "type": "ground", "voltage": 0.0 }
  ],
  "electrical": { "operatingVoltage": 3.3, "maxCurrent": 0.5, "quiescentCurrent": 0.05, "peakCurrent": 1.2, "powerConsumption": 0.08 },
  "physical":   { "dimensions": { "length": 49, "width": 26, "height": 13 }, "mass": 9, "mounting": "modular" },
  "thermal":    { "operatingTemperature": { "min": -40, "max": 85 }, "thermalResistance": 50, "dissipation": 0.5 },
  "validation": { "status": "official", "issues": [] }
})"};

const std::string kSensorJson{R"({
  "id": "sensor.hcsr04.generic",
  "name": "HC-SR04 Ultrasonic",
  "category": "Sensors/Distance/Ultrasonic",
  "description": "Ultrasonic sensor",
  "simulationLevel": "functional",
  "tags": ["sensor", "ultrasonic"],
  "pins": [
    { "id": "ECHO", "name": "Echo", "type": "gpio", "voltage": 5.0, "maxCurrent": 0.01 }
  ],
  "electrical": { "operatingVoltage": 5.0, "maxCurrent": 0.015 },
  "physical":   { "dimensions": { "length": 43, "width": 20, "height": 17 }, "mass": 5 },
  "thermal":    { "operatingTemperature": { "min": -15, "max": 70 } },
  "validation": { "status": "official", "issues": [] }
})"};

// ---------------------------------------------------------------------------
// File helpers
// ---------------------------------------------------------------------------

std::filesystem::path tempDir() {
  return std::filesystem::temp_directory_path() / "nexussim-reg-tests";
}

// Write a JSON array file from a list of component JSON strings.
std::filesystem::path writeArrayFile(const std::vector<std::string>& items,
                                     const std::string& filename) {
  std::filesystem::create_directories(tempDir());
  const auto path = tempDir() / filename;
  std::ofstream f(path);
  f << "[";
  for (std::size_t i = 0; i < items.size(); ++i) {
    f << items[i];
    if (i + 1 < items.size()) {
      f << ",";
    }
  }
  f << "]";
  return path;
}

// Write a project-local components file under <projectRoot>/components/.
void writeLocalComponentsFile(const std::filesystem::path& projectRoot,
                               const std::vector<std::string>& items) {
  const auto dir = projectRoot / "components";
  std::filesystem::create_directories(dir);
  std::ofstream f(dir / "local-components.json");
  f << "{\"schemaVersion\":\"1.0.0\",\"components\":[";
  for (std::size_t i = 0; i < items.size(); ++i) {
    f << items[i];
    if (i + 1 < items.size()) {
      f << ",";
    }
  }
  f << "]}";
}

// ---------------------------------------------------------------------------
// Test 1: Load built-in registry from a JSON array file
// ---------------------------------------------------------------------------
void testLoadBuiltInRegistry() {
  const std::vector<std::string> items{kEsp32Json, kSensorJson};
  const auto path = writeArrayFile(items, "t1-builtin.json");

  ComponentRegistryEngine engine;
  const auto r = engine.loadFromFile(path);
  assert(r.success);
  assert(r.loadedCount == 2);
  assert(r.skippedCount == 0);
  assert(r.diagnostics.empty());
  assert(engine.componentCount() == 2);
}

// ---------------------------------------------------------------------------
// Test 2: Load project-local registry alongside built-ins
// ---------------------------------------------------------------------------
void testLoadProjectLocalRegistry() {
  const std::vector<std::string> builtins{kEsp32Json};
  const auto builtinPath = writeArrayFile(builtins, "t2-builtin.json");

  const auto projectRoot = tempDir() / "t2-proj";
  std::filesystem::create_directories(projectRoot);

  const std::string localSensorJson{R"({
    "id": "custom.sensor.local",
    "name": "My Local Sensor",
    "category": "Sensors/Custom",
    "simulationLevel": "stub",
    "pins": [{ "id": "OUT", "name": "Output", "type": "gpio", "voltage": 3.3 }],
    "electrical": { "operatingVoltage": 3.3, "maxCurrent": 0.01 },
    "physical": { "dimensions": { "length": 10, "width": 10, "height": 5 }, "mass": 2 }
  })"};
  writeLocalComponentsFile(projectRoot, std::vector<std::string>{localSensorJson});

  ComponentRegistryEngine engine;
  engine.loadFromFile(builtinPath);
  const auto localResult = engine.loadProjectComponents(projectRoot);
  assert(localResult.success);
  assert(localResult.loadedCount == 1);
  assert(engine.componentCount() == 2);

  const auto lookup = engine.getComponentById("custom.sensor.local");
  assert(lookup.found);
  assert(lookup.component->name == "My Local Sensor");
}

// ---------------------------------------------------------------------------
// Test 3: Component lookup by ID
// ---------------------------------------------------------------------------
void testComponentLookupById() {
  const std::vector<std::string> items{kEsp32Json, kSensorJson};
  const auto path = writeArrayFile(items, "t3.json");
  ComponentRegistryEngine engine;
  engine.loadFromFile(path);

  const auto hit = engine.getComponentById("board.esp32.devkit");
  assert(hit.found);
  assert(hit.component.has_value());
  assert(hit.component->name == "ESP32 DevKit");

  const auto miss = engine.getComponentById("nonexistent.component");
  assert(!miss.found);
  assert(!miss.errorMessage.empty());
}

// ---------------------------------------------------------------------------
// Test 4: Search by category prefix
// ---------------------------------------------------------------------------
void testSearchByCategory() {
  const std::vector<std::string> items{kEsp32Json, kSensorJson};
  const auto path = writeArrayFile(items, "t4.json");
  ComponentRegistryEngine engine;
  engine.loadFromFile(path);

  ComponentSearchQuery q;
  q.categoryPrefix = "Boards";
  const auto r = engine.searchComponents(q);
  assert(r.totalCount == 1);
  assert(r.components[0].id == "board.esp32.devkit");

  q.categoryPrefix = "Sensors";
  const auto r2 = engine.searchComponents(q);
  assert(r2.totalCount == 1);
  assert(r2.components[0].id == "sensor.hcsr04.generic");

  q.categoryPrefix = "";
  const auto all = engine.searchComponents(q);
  assert(all.totalCount == 2);
}

// ---------------------------------------------------------------------------
// Test 5: Search by pin type (interface/protocol)
// ---------------------------------------------------------------------------
void testSearchByPinType() {
  const std::vector<std::string> items{kEsp32Json, kSensorJson};
  const auto path = writeArrayFile(items, "t5.json");
  ComponentRegistryEngine engine;
  engine.loadFromFile(path);

  ComponentSearchQuery q;
  q.pinType = "pwm";
  const auto r = engine.searchComponents(q);
  assert(r.totalCount == 1);
  assert(r.components[0].id == "board.esp32.devkit");

  q.pinType = "gpio";
  const auto r2 = engine.searchComponents(q);
  assert(r2.totalCount == 1);
  assert(r2.components[0].id == "sensor.hcsr04.generic");

  q.pinType = "i2c";
  const auto r3 = engine.searchComponents(q);
  assert(r3.totalCount == 0);
}

// ---------------------------------------------------------------------------
// Test 6: Duplicate component ID detection
// ---------------------------------------------------------------------------
void testDuplicateIdDetection() {
  const std::vector<std::string> items{kEsp32Json, kEsp32Json};
  const auto path = writeArrayFile(items, "t6.json");
  ComponentRegistryEngine engine;
  const auto r = engine.loadFromFile(path);
  assert(r.success);
  assert(r.loadedCount == 1);
  assert(r.skippedCount == 1);
  assert(!r.diagnostics.empty());
  assert(r.diagnostics[0].severity == DiagnosticSeverity::Warning);
  assert(engine.componentCount() == 1);
}

// ---------------------------------------------------------------------------
// Test 7: Invalid schema (malformed JSON) produces errors, not crash
// ---------------------------------------------------------------------------
void testInvalidSchemaMalformedJson() {
  const auto result =
      ComponentRegistryEngine{}.validateComponentJson("{ this is not valid json }");
  assert(!result.valid);
  assert(!result.errors.empty());
}

// ---------------------------------------------------------------------------
// Test 8: Missing required fields produce validation errors
// ---------------------------------------------------------------------------
void testMissingRequiredFields() {
  const auto result = ComponentRegistryEngine{}.validateComponentJson(
      R"({"simulationLevel":"stub","pins":[]})");
  assert(!result.valid);

  bool hasIdError       = false;
  bool hasNameError     = false;
  bool hasCategoryError = false;
  for (const auto& e : result.errors) {
    if (e.find("'id'")       != std::string::npos) { hasIdError       = true; }
    if (e.find("'name'")     != std::string::npos) { hasNameError     = true; }
    if (e.find("'category'") != std::string::npos) { hasCategoryError = true; }
  }
  assert(hasIdError);
  assert(hasNameError);
  assert(hasCategoryError);
}

// ---------------------------------------------------------------------------
// Test 9: Non-negative power and physical validation
// ---------------------------------------------------------------------------
void testNonNegativeValidation() {
  const std::string badJson{R"({
    "id": "test.neg",
    "name": "Bad Component",
    "category": "Test",
    "simulationLevel": "stub",
    "pins": [],
    "electrical": { "operatingVoltage": -1.0, "maxCurrent": 0.1 },
    "physical": { "dimensions": { "length": -5, "width": 10, "height": 10 }, "mass": 5 }
  })"};
  const auto result = ComponentRegistryEngine{}.validateComponentJson(badJson);
  assert(!result.valid);

  bool hasVoltageError = false;
  bool hasDimError     = false;
  for (const auto& e : result.errors) {
    if (e.find("operatingVoltage") != std::string::npos) { hasVoltageError = true; }
    if (e.find("dimensions")       != std::string::npos) { hasDimError     = true; }
  }
  assert(hasVoltageError);
  assert(hasDimError);
}

// ---------------------------------------------------------------------------
// Test 10: Built-ins remain available when project components try to override
// ---------------------------------------------------------------------------
void testBuiltInsUnaffectedByProjectLoad() {
  const std::vector<std::string> builtins{kEsp32Json};
  const auto builtinPath = writeArrayFile(builtins, "t10-builtin.json");

  const auto projectRoot = tempDir() / "t10-proj";
  std::filesystem::create_directories(projectRoot);

  // Attempt to register a built-in ID via local-components; it must be rejected.
  writeLocalComponentsFile(projectRoot, std::vector<std::string>{kEsp32Json});

  ComponentRegistryEngine engine;
  engine.loadFromFile(builtinPath);
  const auto localResult = engine.loadProjectComponents(projectRoot);

  assert(localResult.success);
  assert(localResult.skippedCount == 1);
  assert(engine.componentCount() == 1);

  // Original built-in is intact.
  const auto lookup = engine.getComponentById("board.esp32.devkit");
  assert(lookup.found);
  assert(lookup.component->validationStatus == "official");
}

} // namespace

int main() {
  testLoadBuiltInRegistry();
  testLoadProjectLocalRegistry();
  testComponentLookupById();
  testSearchByCategory();
  testSearchByPinType();
  testDuplicateIdDetection();
  testInvalidSchemaMalformedJson();
  testMissingRequiredFields();
  testNonNegativeValidation();
  testBuiltInsUnaffectedByProjectLoad();
  return 0;
}
