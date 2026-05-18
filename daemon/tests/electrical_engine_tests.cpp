// ElectricalEngine tests.
//
// Exercises SchematicStore, ElectricalGraph, ElectricalValidator, and the
// public ElectricalEngine API. All I/O uses real temp directories; no
// hard-coded paths. Each test is self-contained via TempGuard.

#include <algorithm>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <string>

#include <nexussim/electrical/ElectricalEngine.hpp>
#include <nexussim/registry/ComponentRegistryEngine.hpp>

namespace {

namespace fs = std::filesystem;
using nexussim::electrical::AddElectricalComponentRequest;
using nexussim::electrical::ConnectPinsRequest;
using nexussim::electrical::DisconnectPinsRequest;
using nexussim::electrical::ElectricalDiagnosticSeverity;
using nexussim::electrical::ElectricalEngine;
using nexussim::electrical::ElectricalPinRef;
using nexussim::registry::ComponentRegistryEngine;

// ── JSON fixtures ─────────────────────────────────────────────────────────────

// ESP32 DevKit: 3.3V GPIO, UART TX/RX, I2C SDA/SCL, SPI MOSI/MISO.
const std::string kEsp32Json{R"({
  "id": "board.esp32.devkit",
  "name": "ESP32 DevKit",
  "category": "Boards/Microcontroller/ESP32",
  "description": "ESP32 dev board",
  "simulationLevel": "functional",
  "tags": ["microcontroller"],
  "pins": [
    { "id": "GPIO18", "name": "GPIO 18", "type": "gpio",   "voltage": 3.3, "maxCurrent": 0.04 },
    { "id": "GND",    "name": "Ground",  "type": "ground", "voltage": 0.0 },
    { "id": "VCC",    "name": "3.3V",    "type": "power",  "voltage": 3.3 },
    { "id": "TX0",    "name": "UART0 TX","type": "uart",   "voltage": 3.3 },
    { "id": "RX0",    "name": "UART0 RX","type": "uart",   "voltage": 3.3 },
    { "id": "SDA",    "name": "I2C SDA", "type": "i2c",    "voltage": 3.3 },
    { "id": "SCL",    "name": "I2C SCL", "type": "i2c",    "voltage": 3.3 },
    { "id": "MOSI",   "name": "SPI MOSI","type": "spi",    "voltage": 3.3 },
    { "id": "MISO",   "name": "SPI MISO","type": "spi",    "voltage": 3.3 }
  ],
  "electrical": { "operatingVoltage": 3.3 },
  "physical":   { "dimensions": { "length": 49, "width": 26, "height": 13 } },
  "thermal":    { "operatingTemperature": { "min": -40, "max": 85 } },
  "validation": { "status": "official", "issues": [] }
})"};

// HC-SR04: 5V signal pins — triggers voltage mismatch with ESP32.
const std::string kSensorJson{R"({
  "id": "sensor.hcsr04.generic",
  "name": "HC-SR04 Ultrasonic",
  "category": "Sensors/Distance/Ultrasonic",
  "description": "5V ultrasonic sensor",
  "simulationLevel": "functional",
  "tags": ["sensor"],
  "pins": [
    { "id": "ECHO", "name": "Echo",    "type": "gpio",   "voltage": 5.0 },
    { "id": "TRIG", "name": "Trigger", "type": "gpio",   "voltage": 5.0 },
    { "id": "VCC",  "name": "5V",      "type": "power",  "voltage": 5.0 },
    { "id": "GND",  "name": "Ground",  "type": "ground", "voltage": 0.0 }
  ],
  "electrical": { "operatingVoltage": 5.0 },
  "physical":   { "dimensions": { "length": 43, "width": 20, "height": 17 } },
  "thermal":    { "operatingTemperature": { "min": -15, "max": 70 } },
  "validation": { "status": "official", "issues": [] }
})"};

// Generic LED: 3.3V ANODE pin.
const std::string kLedJson{R"({
  "id": "actuator.led.generic",
  "name": "Generic LED",
  "category": "Actuators/LED",
  "description": "Generic LED",
  "simulationLevel": "functional",
  "tags": ["led"],
  "pins": [
    { "id": "ANODE",   "name": "Anode",   "type": "gpio",   "voltage": 3.3 },
    { "id": "CATHODE", "name": "Cathode", "type": "ground", "voltage": 0.0 }
  ],
  "electrical": { "operatingVoltage": 3.3 },
  "physical":   { "dimensions": { "length": 5, "width": 5, "height": 10 } },
  "thermal":    { "operatingTemperature": { "min": -20, "max": 75 } },
  "validation": { "status": "official", "issues": [] }
})"};

// ── Helpers ───────────────────────────────────────────────────────────────────

struct TempGuard {
  fs::path path;
  ~TempGuard() {
    std::error_code ec;
    fs::remove_all(path, ec);
  }
};

// Create <tmp>/nexussim-elec-<label>/hardware/ and return the project root.
fs::path makeProject(const std::string& label) {
  const auto root = fs::temp_directory_path() / ("nexussim-elec-" + label);
  fs::create_directories(root / "hardware");
  return root;
}

void writeFile(const fs::path& p, const std::string& content) {
  std::ofstream f(p);
  f << content;
}

// Build a ComponentRegistryEngine loaded with the three test components.
ComponentRegistryEngine makeRegistry() {
  const auto tmp = fs::temp_directory_path() / "nexussim-elec-reg-tmp.json";
  writeFile(tmp, "[" + kEsp32Json + "," + kSensorJson + "," + kLedJson + "]");
  ComponentRegistryEngine reg;
  reg.loadFromFile(tmp);
  std::error_code ec;
  fs::remove(tmp, ec);
  return reg;
}

// ── Tests ─────────────────────────────────────────────────────────────────────

// 1. Load an empty (fresh) project — no hardware/ files yet.
void testLoadEmptyProject() {
  const auto root = makeProject("load-empty");
  TempGuard guard{root};

  ElectricalEngine engine;
  const auto r = engine.loadProject(root);
  assert(r.success);
  assert(engine.listComponents().empty());
  assert(engine.listNets().empty());
}

// 2. Add a valid component instance.
void testAddValidComponent() {
  const auto root = makeProject("add-component");
  TempGuard guard{root};

  ElectricalEngine engine;
  engine.loadProject(root);

  AddElectricalComponentRequest req;
  req.instanceId  = "esp32-1";
  req.componentId = "board.esp32.devkit";
  req.displayName = "Main MCU";

  const auto r = engine.addComponent(req);
  assert(r.success);
  const auto comps = engine.listComponents();
  assert(comps.size() == 1);
  assert(comps[0].instanceId  == "esp32-1");
  assert(comps[0].componentId == "board.esp32.devkit");
}

// 3. Adding a duplicate instance ID must fail.
void testAddDuplicateComponentFails() {
  const auto root = makeProject("add-dup");
  TempGuard guard{root};

  ElectricalEngine engine;
  engine.loadProject(root);

  AddElectricalComponentRequest req;
  req.instanceId  = "esp32-1";
  req.componentId = "board.esp32.devkit";

  assert(engine.addComponent(req).success);
  const auto r2 = engine.addComponent(req);
  assert(!r2.success);
  assert(r2.errorCode == "ELEC_DUPLICATE_INSTANCE");
}

// 4. Connect a GPIO output to an LED ANODE (matching voltages).
void testConnectValidGpioToLed() {
  const auto root = makeProject("connect-gpio-led");
  TempGuard guard{root};

  const auto reg = makeRegistry();
  ElectricalEngine engine(&reg);
  engine.loadProject(root);

  { AddElectricalComponentRequest r;
    r.instanceId = "esp32-1"; r.componentId = "board.esp32.devkit";
    assert(engine.addComponent(r).success); }

  { AddElectricalComponentRequest r;
    r.instanceId = "led-1"; r.componentId = "actuator.led.generic";
    assert(engine.addComponent(r).success); }

  ConnectPinsRequest req;
  req.netId   = "net-gpio-led";
  req.netName = "GPIO LED Signal";
  req.netType = "signal";
  req.from    = {"esp32-1", "GPIO18"};
  req.to      = {"led-1",   "ANODE"};

  const auto r = engine.connectPins(req);
  assert(r.success);
  assert(engine.listNets().size() == 1);
}

// 5. Detect a component whose componentId is not in the registry.
void testDetectMissingComponent() {
  const auto root = makeProject("missing-component");
  TempGuard guard{root};

  const auto reg = makeRegistry();
  ElectricalEngine engine(&reg);
  engine.loadProject(root);

  AddElectricalComponentRequest req;
  req.instanceId  = "unknown-1";
  req.componentId = "sensor.nonexistent.xyz";
  engine.addComponent(req);

  const auto vr = engine.validate();
  const bool hasError = std::any_of(vr.diagnostics.begin(), vr.diagnostics.end(),
      [](const auto& d) {
        return d.code == "ELEC_MISSING_COMPONENT" &&
               d.severity == ElectricalDiagnosticSeverity::Error;
      });
  assert(hasError);
}

// 6. Detect a net referencing a pin that does not exist on its component.
void testDetectMissingPin() {
  const auto root = makeProject("missing-pin");
  TempGuard guard{root};

  // Write schematic.json with a bad pin reference directly.
  const std::string schematicJson = R"({
    "schemaVersion": "1.0.0",
    "components": [
      { "instanceId": "esp32-1", "componentId": "board.esp32.devkit", "displayName": "MCU" }
    ],
    "nets": [
      {
        "netId": "net-1",
        "name": "Bad Net",
        "type": "signal",
        "connections": [
          { "instanceId": "esp32-1", "pin": "NONEXISTENT_PIN" }
        ]
      }
    ]
  })";
  writeFile(root / "hardware" / "schematic.json", schematicJson);

  const auto reg = makeRegistry();
  ElectricalEngine engine(&reg);
  const auto lr = engine.loadProject(root);
  assert(lr.success);

  const auto vr = engine.validate();
  const bool found = std::any_of(vr.diagnostics.begin(), vr.diagnostics.end(),
      [](const auto& d) { return d.code == "ELEC_PIN_NOT_FOUND"; });
  assert(found);
}

// 7. Detect voltage mismatch: 5V HC-SR04 ECHO wired to 3.3V ESP32 GPIO.
void testDetectVoltageMismatch() {
  const auto root = makeProject("voltage-mismatch");
  TempGuard guard{root};

  const auto reg = makeRegistry();
  ElectricalEngine engine(&reg);
  engine.loadProject(root);

  { AddElectricalComponentRequest r;
    r.instanceId = "esp32-1"; r.componentId = "board.esp32.devkit";
    engine.addComponent(r); }

  { AddElectricalComponentRequest r;
    r.instanceId = "sensor-1"; r.componentId = "sensor.hcsr04.generic";
    engine.addComponent(r); }

  ConnectPinsRequest req;
  req.netId   = "net-mismatch";
  req.netType = "signal";
  req.from    = {"sensor-1", "ECHO"};   // 5V
  req.to      = {"esp32-1",  "GPIO18"}; // 3.3V
  assert(engine.connectPins(req).success);

  const auto vr = engine.validate();
  const bool found = std::any_of(vr.diagnostics.begin(), vr.diagnostics.end(),
      [](const auto& d) { return d.code == "ELEC_VOLTAGE_MISMATCH"; });
  assert(found);
}

// 8. Detect missing ground when signal nets exist.
void testDetectMissingGround() {
  const auto root = makeProject("missing-ground");
  TempGuard guard{root};

  const auto reg = makeRegistry();
  ElectricalEngine engine(&reg);
  engine.loadProject(root);

  { AddElectricalComponentRequest r;
    r.instanceId = "esp32-1"; r.componentId = "board.esp32.devkit";
    engine.addComponent(r); }

  { AddElectricalComponentRequest r;
    r.instanceId = "led-1"; r.componentId = "actuator.led.generic";
    engine.addComponent(r); }

  ConnectPinsRequest req;
  req.netId   = "net-signal";
  req.netType = "signal";
  req.from    = {"esp32-1", "GPIO18"};
  req.to      = {"led-1",   "ANODE"};
  engine.connectPins(req);

  const auto vr = engine.validate();
  const bool found = std::any_of(vr.diagnostics.begin(), vr.diagnostics.end(),
      [](const auto& d) { return d.code == "ELEC_MISSING_GROUND"; });
  assert(found);
}

// 9. Detect missing power net when components are present.
void testDetectMissingPower() {
  const auto root = makeProject("missing-power");
  TempGuard guard{root};

  const auto reg = makeRegistry();
  ElectricalEngine engine(&reg);
  engine.loadProject(root);

  AddElectricalComponentRequest req;
  req.instanceId  = "esp32-1";
  req.componentId = "board.esp32.devkit";
  engine.addComponent(req);

  const auto vr = engine.validate();
  const bool found = std::any_of(vr.diagnostics.begin(), vr.diagnostics.end(),
      [](const auto& d) { return d.code == "ELEC_MISSING_POWER"; });
  assert(found);
}

// 10. Detect UART TX-to-TX wiring error.
void testDetectUartTxTxMismatch() {
  const auto root = makeProject("uart-tx-tx");
  TempGuard guard{root};

  const auto reg = makeRegistry();
  ElectricalEngine engine(&reg);
  engine.loadProject(root);

  { AddElectricalComponentRequest r;
    r.instanceId = "esp1"; r.componentId = "board.esp32.devkit";
    engine.addComponent(r); }

  { AddElectricalComponentRequest r;
    r.instanceId = "esp2"; r.componentId = "board.esp32.devkit";
    engine.addComponent(r); }

  ConnectPinsRequest req;
  req.netId   = "net-uart";
  req.netType = "signal";
  req.from    = {"esp1", "TX0"};  // TX → TX: protocol error
  req.to      = {"esp2", "TX0"};
  engine.connectPins(req);

  const auto vr = engine.validate();
  const bool found = std::any_of(vr.diagnostics.begin(), vr.diagnostics.end(),
      [](const auto& d) { return d.code == "ELEC_PROTOCOL_MISMATCH"; });
  assert(found);
}

// 11. Detect I2C SDA and SCL on the same net.
void testDetectI2cSdaSclMixed() {
  const auto root = makeProject("i2c-mixed");
  TempGuard guard{root};

  const auto reg = makeRegistry();
  ElectricalEngine engine(&reg);
  engine.loadProject(root);

  { AddElectricalComponentRequest r;
    r.instanceId = "esp1"; r.componentId = "board.esp32.devkit";
    engine.addComponent(r); }

  { AddElectricalComponentRequest r;
    r.instanceId = "esp2"; r.componentId = "board.esp32.devkit";
    engine.addComponent(r); }

  ConnectPinsRequest req;
  req.netId   = "net-i2c-bad";
  req.netType = "signal";
  req.from    = {"esp1", "SDA"};  // SDA and SCL on same net
  req.to      = {"esp2", "SCL"};
  engine.connectPins(req);

  const auto vr = engine.validate();
  const bool found = std::any_of(vr.diagnostics.begin(), vr.diagnostics.end(),
      [](const auto& d) { return d.code == "ELEC_PROTOCOL_MISMATCH"; });
  assert(found);
}

// 12. Malformed schematic.json must return a clean parse error (no crash).
void testInvalidSchematicJsonReturnsError() {
  const auto root = makeProject("invalid-json");
  TempGuard guard{root};

  writeFile(root / "hardware" / "schematic.json", "{ this is not valid json !!!");

  ElectricalEngine engine;
  const auto r = engine.loadProject(root);
  assert(!r.success);
  assert(r.errorCode == "ELEC_PARSE_ERROR");
}

// 13. Save and reload round-trip preserves schematic data.
void testSavePreservesValidJson() {
  const auto root = makeProject("save-json");
  TempGuard guard{root};

  const auto reg = makeRegistry();
  ElectricalEngine engine(&reg);
  engine.loadProject(root);

  { AddElectricalComponentRequest r;
    r.instanceId = "esp32-1"; r.componentId = "board.esp32.devkit";
    r.displayName = "Main MCU";
    assert(engine.addComponent(r).success); }

  const auto saveResult = engine.save();
  assert(saveResult.success);

  ElectricalEngine engine2;
  assert(engine2.loadProject(root).success);
  const auto comps = engine2.listComponents();
  assert(comps.size() == 1);
  assert(comps[0].instanceId  == "esp32-1");
  assert(comps[0].displayName == "Main MCU");
}

// ── Entry point ───────────────────────────────────────────────────────────────

} // namespace

int main() {
  testLoadEmptyProject();
  testAddValidComponent();
  testAddDuplicateComponentFails();
  testConnectValidGpioToLed();
  testDetectMissingComponent();
  testDetectMissingPin();
  testDetectVoltageMismatch();
  testDetectMissingGround();
  testDetectMissingPower();
  testDetectUartTxTxMismatch();
  testDetectI2cSdaSclMixed();
  testInvalidSchematicJsonReturnsError();
  testSavePreservesValidJson();
  return 0;
}
