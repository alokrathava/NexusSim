#include <nexussim/electrical/ElectricalValidator.hpp>

#include <algorithm>
#include <cctype>
#include <map>
#include <set>
#include <string>

namespace nexussim::electrical {

namespace {

ElectricalDiagnostic makeDiag(
    ElectricalDiagnosticSeverity severity,
    const std::string& code,
    const std::string& message,
    std::optional<std::string> instanceId = std::nullopt,
    std::optional<std::string> netId = std::nullopt) {
  ElectricalDiagnostic d;
  d.severity   = severity;
  d.code       = code;
  d.message    = message;
  d.instanceId = std::move(instanceId);
  d.netId      = std::move(netId);
  return d;
}

std::string toUpper(std::string s) {
  for (char& c : s) {
    c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  }
  return s;
}

bool containsUpper(const std::string& s, const char* sub) {
  return toUpper(s).find(sub) != std::string::npos;
}

// Build instanceId → componentId map from the schematic.
std::map<std::string, std::string> buildInstanceMap(const SchematicStore& s) {
  std::map<std::string, std::string> m;
  for (const auto& inst : s.components()) {
    m[inst.instanceId] = inst.componentId;
  }
  return m;
}

} // namespace

// ── Entry point ───────────────────────────────────────────────────────────────

std::vector<ElectricalDiagnostic> ElectricalValidator::validate(
    const SchematicStore& schematic,
    const registry::ComponentRegistryEngine* registry) const {
  std::vector<ElectricalDiagnostic> out;
  checkUniqueInstanceIds(schematic, out);
  checkComponentsExistInRegistry(schematic, registry, out);
  checkPinsExist(schematic, registry, out);
  checkVoltageMismatch(schematic, registry, out);
  checkGroundNetExists(schematic, out);
  checkPowerNetExists(schematic, out);
  checkDanglingComponents(schematic, out);
  checkDuplicateConnections(schematic, out);
  checkUartTxRxMapping(schematic, registry, out);
  checkI2cNetStructure(schematic, registry, out);
  checkSpiNetStructure(schematic, registry, out);
  return out;
}

// ── Rules ─────────────────────────────────────────────────────────────────────

void ElectricalValidator::checkUniqueInstanceIds(
    const SchematicStore& s,
    std::vector<ElectricalDiagnostic>& out) const {
  std::set<std::string> seen;
  for (const auto& inst : s.components()) {
    if (!seen.insert(inst.instanceId).second) {
      out.push_back(makeDiag(
          ElectricalDiagnosticSeverity::Error,
          "ELEC_DUPLICATE_INSTANCE",
          "Duplicate component instance ID: '" + inst.instanceId + "'.",
          inst.instanceId));
    }
  }
}

void ElectricalValidator::checkComponentsExistInRegistry(
    const SchematicStore& s,
    const registry::ComponentRegistryEngine* reg,
    std::vector<ElectricalDiagnostic>& out) const {
  if (!reg) return;
  for (const auto& inst : s.components()) {
    const auto r = reg->getComponentById(inst.componentId);
    if (!r.found) {
      out.push_back(makeDiag(
          ElectricalDiagnosticSeverity::Error,
          "ELEC_MISSING_COMPONENT",
          "Component '" + inst.componentId + "' (instance '" + inst.instanceId +
              "') is not in the component registry. "
              "Add it to the registry or check the component ID.",
          inst.instanceId));
    }
  }
}

void ElectricalValidator::checkPinsExist(
    const SchematicStore& s,
    const registry::ComponentRegistryEngine* reg,
    std::vector<ElectricalDiagnostic>& out) const {
  if (!reg) return;
  const auto instanceMap = buildInstanceMap(s);

  for (const auto& net : s.nets()) {
    for (const auto& ref : net.connections) {
      const auto cit = instanceMap.find(ref.instanceId);
      if (cit == instanceMap.end()) {
        out.push_back(makeDiag(
            ElectricalDiagnosticSeverity::Error,
            "ELEC_MISSING_COMPONENT",
            "Net '" + net.netId + "' references unknown instance '" +
                ref.instanceId + "'.",
            ref.instanceId, net.netId));
        continue;
      }
      const auto r = reg->getComponentById(cit->second);
      if (!r.found || !r.component.has_value()) continue;

      const auto& pins = r.component->pins;
      const bool found = std::any_of(pins.begin(), pins.end(),
          [&](const registry::ComponentPin& p) { return p.id == ref.pin; });
      if (!found) {
        out.push_back(makeDiag(
            ElectricalDiagnosticSeverity::Error,
            "ELEC_PIN_NOT_FOUND",
            "Pin '" + ref.pin + "' does not exist on component '" + cit->second +
                "' (instance '" + ref.instanceId + "'). "
                "Check the pin ID against the component definition.",
            ref.instanceId, net.netId));
      }
    }
  }
}

void ElectricalValidator::checkVoltageMismatch(
    const SchematicStore& s,
    const registry::ComponentRegistryEngine* reg,
    std::vector<ElectricalDiagnostic>& out) const {
  if (!reg) return;
  const auto instanceMap = buildInstanceMap(s);

  for (const auto& net : s.nets()) {
    if (net.type != "signal") continue;
    if (net.connections.size() < 2) continue;

    struct PinInfo {
      std::string instanceId;
      std::string pin;
      double voltage{0.0};
    };
    std::vector<PinInfo> infos;

    for (const auto& ref : net.connections) {
      const auto cit = instanceMap.find(ref.instanceId);
      if (cit == instanceMap.end()) continue;
      const auto r = reg->getComponentById(cit->second);
      if (!r.found || !r.component.has_value()) continue;
      const auto& pins = r.component->pins;
      const auto pit = std::find_if(pins.begin(), pins.end(),
          [&](const registry::ComponentPin& p) { return p.id == ref.pin; });
      if (pit == pins.end() || pit->voltage <= 0.0) continue;
      infos.push_back({ref.instanceId, ref.pin, pit->voltage});
    }

    if (infos.size() < 2) continue;

    constexpr double kEps = 0.05;
    std::size_t maxIdx = 0;
    std::size_t minIdx = 0;
    for (std::size_t i = 1; i < infos.size(); ++i) {
      if (infos[i].voltage > infos[maxIdx].voltage) maxIdx = i;
      if (infos[i].voltage < infos[minIdx].voltage) minIdx = i;
    }

    if (infos[maxIdx].voltage - infos[minIdx].voltage > kEps) {
      out.push_back(makeDiag(
          ElectricalDiagnosticSeverity::Warning,
          "ELEC_VOLTAGE_MISMATCH",
          "Voltage mismatch in net '" + net.netId + "': " +
              infos[maxIdx].instanceId + "." + infos[maxIdx].pin + " is " +
              std::to_string(infos[maxIdx].voltage) + " V but " +
              infos[minIdx].instanceId + "." + infos[minIdx].pin + " is " +
              std::to_string(infos[minIdx].voltage) +
              " V. Direct connection may damage the lower-voltage pin. "
              "Add a voltage divider or logic level shifter.",
          std::nullopt, net.netId));
    }
  }
}

void ElectricalValidator::checkGroundNetExists(
    const SchematicStore& s,
    std::vector<ElectricalDiagnostic>& out) const {
  const bool hasSignalOrPower = std::any_of(s.nets().begin(), s.nets().end(),
      [](const ElectricalNet& n) {
        return n.type == "signal" || n.type == "power";
      });
  if (!hasSignalOrPower) return;

  const bool hasGround = std::any_of(s.nets().begin(), s.nets().end(),
      [](const ElectricalNet& n) { return n.type == "ground"; });
  if (!hasGround) {
    out.push_back(makeDiag(
        ElectricalDiagnosticSeverity::Error,
        "ELEC_MISSING_GROUND",
        "No ground net found. Components connected via signal or power nets "
        "require a shared ground reference. "
        "Add a ground-type net connecting all component GND pins."));
  }
}

void ElectricalValidator::checkPowerNetExists(
    const SchematicStore& s,
    std::vector<ElectricalDiagnostic>& out) const {
  if (s.components().empty()) return;
  const bool hasPower = std::any_of(s.nets().begin(), s.nets().end(),
      [](const ElectricalNet& n) { return n.type == "power"; });
  if (!hasPower) {
    out.push_back(makeDiag(
        ElectricalDiagnosticSeverity::Warning,
        "ELEC_MISSING_POWER",
        "No power net found. "
        "Add a power-type net to supply voltage to component VCC/3V3/5V pins."));
  }
}

void ElectricalValidator::checkDanglingComponents(
    const SchematicStore& s,
    std::vector<ElectricalDiagnostic>& out) const {
  std::set<std::string> connected;
  for (const auto& net : s.nets()) {
    for (const auto& ref : net.connections) {
      connected.insert(ref.instanceId);
    }
  }
  for (const auto& inst : s.components()) {
    if (connected.find(inst.instanceId) == connected.end()) {
      out.push_back(makeDiag(
          ElectricalDiagnosticSeverity::Warning,
          "ELEC_DANGLING_COMPONENT",
          "Component '" + inst.instanceId + "' (" + inst.componentId +
              ") has no connections in any net. "
              "Connect its pins to power, ground, or signal nets.",
          inst.instanceId));
    }
  }
}

void ElectricalValidator::checkDuplicateConnections(
    const SchematicStore& s,
    std::vector<ElectricalDiagnostic>& out) const {
  std::map<std::pair<std::string, std::string>, std::string> pinToNet;
  for (const auto& net : s.nets()) {
    for (const auto& ref : net.connections) {
      const auto key = std::make_pair(ref.instanceId, ref.pin);
      const auto [it, inserted] = pinToNet.emplace(key, net.netId);
      if (!inserted) {
        out.push_back(makeDiag(
            ElectricalDiagnosticSeverity::Warning,
            "ELEC_DUPLICATE_CONNECTION",
            "Pin '" + ref.pin + "' on '" + ref.instanceId +
                "' appears in multiple nets: '" + it->second + "' and '" +
                net.netId + "'. A pin can belong to only one net.",
            ref.instanceId, net.netId));
      }
    }
  }
}

void ElectricalValidator::checkUartTxRxMapping(
    const SchematicStore& s,
    const registry::ComponentRegistryEngine* reg,
    std::vector<ElectricalDiagnostic>& out) const {
  if (!reg) return;
  const auto instanceMap = buildInstanceMap(s);

  for (const auto& net : s.nets()) {
    struct UartPin { std::string instanceId; std::string pinId; };
    std::vector<UartPin> uartPins;

    for (const auto& ref : net.connections) {
      const auto cit = instanceMap.find(ref.instanceId);
      if (cit == instanceMap.end()) continue;
      const auto r = reg->getComponentById(cit->second);
      if (!r.found || !r.component.has_value()) continue;
      const auto& pins = r.component->pins;
      const auto pit = std::find_if(pins.begin(), pins.end(),
          [&](const registry::ComponentPin& p) { return p.id == ref.pin; });
      if (pit != pins.end() && pit->type == "uart") {
        uartPins.push_back({ref.instanceId, ref.pin});
      }
    }

    if (uartPins.size() < 2) continue;

    const auto txrx = [](const std::string& pinId) -> std::string {
      const std::string up = [&]() {
        std::string s = pinId;
        for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        return s;
      }();
      if (up.find("TX") != std::string::npos) return "TX";
      if (up.find("RX") != std::string::npos) return "RX";
      return "";
    };

    const std::string role0 = txrx(uartPins[0].pinId);
    const std::string role1 = txrx(uartPins[1].pinId);
    if (!role0.empty() && role0 == role1) {
      out.push_back(makeDiag(
          ElectricalDiagnosticSeverity::Error,
          "ELEC_PROTOCOL_MISMATCH",
          "UART protocol error in net '" + net.netId + "': " +
              uartPins[0].instanceId + "." + uartPins[0].pinId + " and " +
              uartPins[1].instanceId + "." + uartPins[1].pinId + " are both " +
              role0 + ". UART TX must connect to RX, not " + role0 + " to " + role0 + ".",
          std::nullopt, net.netId));
    }
  }
}

void ElectricalValidator::checkI2cNetStructure(
    const SchematicStore& s,
    const registry::ComponentRegistryEngine* reg,
    std::vector<ElectricalDiagnostic>& out) const {
  if (!reg) return;
  const auto instanceMap = buildInstanceMap(s);

  for (const auto& net : s.nets()) {
    int sdaCount = 0;
    int sclCount = 0;

    for (const auto& ref : net.connections) {
      const auto cit = instanceMap.find(ref.instanceId);
      if (cit == instanceMap.end()) continue;
      const auto r = reg->getComponentById(cit->second);
      if (!r.found || !r.component.has_value()) continue;
      const auto& pins = r.component->pins;
      const auto pit = std::find_if(pins.begin(), pins.end(),
          [&](const registry::ComponentPin& p) { return p.id == ref.pin; });
      if (pit == pins.end() || pit->type != "i2c") continue;

      if (containsUpper(ref.pin, "SDA")) ++sdaCount;
      if (containsUpper(ref.pin, "SCL")) ++sclCount;
    }

    if (sdaCount > 0 && sclCount > 0) {
      out.push_back(makeDiag(
          ElectricalDiagnosticSeverity::Error,
          "ELEC_PROTOCOL_MISMATCH",
          "Net '" + net.netId + "' mixes I2C SDA and SCL signals. "
          "SDA and SCL must be on separate nets — one net per signal line.",
          std::nullopt, net.netId));
    }
  }
}

void ElectricalValidator::checkSpiNetStructure(
    const SchematicStore& s,
    const registry::ComponentRegistryEngine* reg,
    std::vector<ElectricalDiagnostic>& out) const {
  if (!reg) return;
  const auto instanceMap = buildInstanceMap(s);

  for (const auto& net : s.nets()) {
    bool hasMosi = false;
    bool hasMiso = false;

    for (const auto& ref : net.connections) {
      const auto cit = instanceMap.find(ref.instanceId);
      if (cit == instanceMap.end()) continue;
      const auto r = reg->getComponentById(cit->second);
      if (!r.found || !r.component.has_value()) continue;
      const auto& pins = r.component->pins;
      const auto pit = std::find_if(pins.begin(), pins.end(),
          [&](const registry::ComponentPin& p) { return p.id == ref.pin; });
      if (pit == pins.end() || pit->type != "spi") continue;

      if (containsUpper(ref.pin, "MOSI")) hasMosi = true;
      if (containsUpper(ref.pin, "MISO")) hasMiso = true;
    }

    if (hasMosi && hasMiso) {
      out.push_back(makeDiag(
          ElectricalDiagnosticSeverity::Error,
          "ELEC_PROTOCOL_MISMATCH",
          "Net '" + net.netId + "' mixes SPI MOSI and MISO signals. "
          "MOSI and MISO must be on separate nets — one net per signal line.",
          std::nullopt, net.netId));
    }
  }
}

} // namespace nexussim::electrical
