#include <nexussim/power/PowerGraph.hpp>
#include <nexussim/electrical/SchematicStore.hpp>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <string>

namespace nexussim::power {

namespace {

std::string toLower(std::string s) {
  for (char& c : s)
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return s;
}

bool catContains(const std::string& cat, const std::string& fragment) {
  return toLower(cat).find(toLower(fragment)) != std::string::npos;
}

bool hasTag(const std::vector<std::string>& tags, const std::string& tag) {
  const std::string t = toLower(tag);
  return std::any_of(tags.begin(), tags.end(),
      [&](const std::string& x) { return toLower(x) == t; });
}

} // namespace

PowerLoadResult PowerGraph::load(const std::filesystem::path& projectRoot,
                                  const registry::ComponentRegistryEngine* registry) {
  clear();

  electrical::SchematicStore schematic;
  const auto schematicPath = projectRoot / "hardware" / "schematic.json";

  std::error_code ec;
  if (std::filesystem::exists(schematicPath, ec)) {
    const auto lr = schematic.load(schematicPath);
    if (!lr.success) {
      return PowerLoadResult::err(lr.errorCode, lr.errorMessage);
    }
  }

  // Detect nets: hasSchematicNets_ and hasGroundNet_.
  const auto& nets = schematic.nets();
  hasSchematicNets_ = !nets.empty();
  hasGroundNet_ = std::any_of(nets.begin(), nets.end(),
      [](const electrical::ElectricalNet& n) { return n.type == "ground"; });

  int sourceIdx = 0;
  int railIdx   = 0;

  for (const auto& inst : schematic.components()) {
    // Look up component definition in the registry.
    registry::ComponentDefinition def{};
    bool found = false;
    if (registry != nullptr) {
      const auto lr = registry->getComponentById(inst.componentId);
      if (lr.found && lr.component.has_value()) {
        def   = *lr.component;
        found = true;
      }
    }

    if (!found) {
      unknownComponents_.push_back(inst.instanceId);
    }

    const auto& cat  = def.category;
    const auto& tags = def.tags;
    const auto& elec = def.electrical;

    // ── Classification ─────────────────────────────────────────────────────────

    const bool isBattery =
        catContains(cat, "battery") ||
        hasTag(tags, "battery") || hasTag(tags, "power-source");

    const bool isBuck =
        catContains(cat, "buck") || catContains(cat, "boost") ||
        hasTag(tags, "buck") || hasTag(tags, "boost") || hasTag(tags, "buck-converter");

    const bool isLinearReg =
        !isBuck && (catContains(cat, "regulator") || hasTag(tags, "regulator") ||
                    hasTag(tags, "linear-regulator"));

    const bool isMotor =
        catContains(cat, "motor") ||
        hasTag(tags, "motor") || hasTag(tags, "dc-motor") || hasTag(tags, "servo");

    const bool isMcu =
        catContains(cat, "microcontroller") || catContains(cat, "mcu") ||
        hasTag(tags, "microcontroller") || hasTag(tags, "mcu") ||
        hasTag(tags, "esp32") || hasTag(tags, "arduino") || hasTag(tags, "stm32");

    const bool isSbc =
        catContains(cat, "sbc") || catContains(cat, "linux") ||
        catContains(cat, "raspberry") ||
        hasTag(tags, "sbc") || hasTag(tags, "raspberry-pi") ||
        hasTag(tags, "jetson") || hasTag(tags, "ai-board");

    const bool isMotorDriver =
        catContains(cat, "motordriver") || catContains(cat, "motor driver") ||
        hasTag(tags, "motor-driver") || hasTag(tags, "h-bridge");

    // ── Build graph entries ───────────────────────────────────────────────────

    if (isBattery) {
      PowerSource ps;
      ps.sourceId        = "source-" + std::to_string(sourceIdx++);
      ps.instanceId      = inst.instanceId;
      ps.type            = PowerSourceType::Battery;
      ps.nominalVoltageV = elec.operatingVoltage > 0.0 ? elec.operatingVoltage : 7.4;

      BatteryProfile bp;
      bp.nominalVoltageV      = ps.nominalVoltageV;
      // electrical.powerConsumption is repurposed as capacity in mAh for batteries.
      bp.capacityMah          = elec.powerConsumption > 0.0 ? elec.powerConsumption : 0.0;
      bp.maxDischargeCurrentA = elec.maxCurrent > 0.0 ? elec.maxCurrent : 0.0;
      ps.battery = bp;

      // Each battery also creates a raw voltage rail.
      VoltageRail rail;
      rail.railId      = "rail-" + std::to_string(railIdx++);
      rail.voltage     = ps.nominalVoltageV;
      rail.maxCurrentA = bp.maxDischargeCurrentA;
      rail.sourceId    = ps.sourceId;
      rails_.push_back(std::move(rail));

      sources_.push_back(std::move(ps));

    } else if (isBuck || isLinearReg) {
      Regulator reg;
      reg.instanceId   = inst.instanceId;
      reg.componentId  = inst.componentId;
      // For regulators, operatingVoltage = output voltage.
      reg.outputVoltage = elec.operatingVoltage > 0.0 ? elec.operatingVoltage : 5.0;
      reg.inputVoltage  = 0.0;  // not derivable from the component schema alone
      reg.maxCurrentA   = elec.maxCurrent > 0.0 ? elec.maxCurrent : 0.0;
      reg.isBuck        = isBuck;

      if (reg.outputVoltage > 0.0) {
        VoltageRail rail;
        rail.railId      = "rail-" + std::to_string(railIdx++);
        rail.voltage     = reg.outputVoltage;
        rail.maxCurrentA = reg.maxCurrentA;
        rail.sourceId    = "reg-" + reg.instanceId;
        rails_.push_back(std::move(rail));
      }

      regulators_.push_back(std::move(reg));

    } else {
      PowerConsumer c;
      c.instanceId      = inst.instanceId;
      c.componentId     = inst.componentId;
      // Prefer quiescentCurrent for typical; fall back to 40% of maxCurrent.
      c.typicalCurrentA  = elec.quiescentCurrent > 0.0 ? elec.quiescentCurrent
                         : (elec.maxCurrent > 0.0 ? elec.maxCurrent * 0.4 : 0.0);
      // Prefer explicit peakCurrent; fall back to maxCurrent.
      c.peakCurrentA     = elec.peakCurrent > 0.0 ? elec.peakCurrent
                         : (elec.maxCurrent > 0.0 ? elec.maxCurrent : 0.0);
      c.operatingVoltage = elec.operatingVoltage;
      c.isMotor          = isMotor;
      c.isMcu            = isMcu;
      c.isSbc            = isSbc;
      c.isMotorDriver    = isMotorDriver;
      consumers_.push_back(std::move(c));
    }
  }

  return PowerLoadResult::ok();
}

void PowerGraph::clear() noexcept {
  sources_.clear();
  rails_.clear();
  consumers_.clear();
  regulators_.clear();
  unknownComponents_.clear();
  hasSchematicNets_ = false;
  hasGroundNet_     = false;
}

const std::vector<PowerSource>&   PowerGraph::sources()   const noexcept { return sources_; }
const std::vector<VoltageRail>&   PowerGraph::rails()     const noexcept { return rails_; }
const std::vector<PowerConsumer>& PowerGraph::consumers() const noexcept { return consumers_; }
const std::vector<Regulator>&     PowerGraph::regulators() const noexcept { return regulators_; }
const std::vector<std::string>&   PowerGraph::unknownComponents() const noexcept { return unknownComponents_; }

bool PowerGraph::hasAnyComponents() const noexcept {
  return !sources_.empty() || !consumers_.empty() || !regulators_.empty();
}
bool PowerGraph::hasSchematicNets() const noexcept { return hasSchematicNets_; }
bool PowerGraph::hasGroundNet()     const noexcept { return hasGroundNet_; }

} // namespace nexussim::power
