#include <nexussim/physical/PhysicalLayoutEngine.hpp>

#include <algorithm>
#include <utility>

namespace nexussim::physical {

const char* layerToString(Layer layer) noexcept {
  switch (layer) {
    case Layer::Bottom: return "bottom";
    case Layer::Middle: return "middle";
    case Layer::Top:    return "top";
    case Layer::Front:  return "front";
    case Layer::Side:   return "side";
    case Layer::Rear:   return "rear";
  }
  return "unknown";
}

std::optional<Layer> parseLayer(const std::string& value) noexcept {
  if (value == "bottom") return Layer::Bottom;
  if (value == "middle") return Layer::Middle;
  if (value == "top")    return Layer::Top;
  if (value == "front")  return Layer::Front;
  if (value == "side")   return Layer::Side;
  if (value == "rear")   return Layer::Rear;
  return std::nullopt;
}

const char* componentRoleToString(ComponentRole role) noexcept {
  switch (role) {
    case ComponentRole::Generic:    return "generic";
    case ComponentRole::Battery:    return "battery";
    case ComponentRole::Wheel:      return "wheel";
    case ComponentRole::Motor:      return "motor";
    case ComponentRole::HeatSource: return "heat_source";
    case ComponentRole::Sensor:     return "sensor";
  }
  return "unknown";
}

PhysicalLayoutEngine::PhysicalLayoutEngine() = default;

std::string PhysicalLayoutEngine::name() const {
  return "PhysicalLayoutEngine";
}

core::EngineStatus PhysicalLayoutEngine::status() const {
  return core::EngineStatus{
      .name    = name(),
      .state   = core::EngineState::Ready,
      .version = "0.1.0",
      .message = "Physical Layout Engine ready. Owns zones and placements (2D MVP)."
  };
}

bool PhysicalLayoutEngine::addZone(Zone zone) {
  if (zone.id.empty() || findZone(zone.id).has_value()) {
    return false;
  }
  zones_.push_back(std::move(zone));
  return true;
}

bool PhysicalLayoutEngine::addPlacement(Placement placement) {
  if (placement.id.empty() || findPlacement(placement.id).has_value()) {
    return false;
  }
  placements_.push_back(std::move(placement));
  return true;
}

bool PhysicalLayoutEngine::removeZone(const std::string& id) {
  const auto before = zones_.size();
  zones_.erase(std::remove_if(zones_.begin(), zones_.end(),
                              [&](const Zone& z) { return z.id == id; }),
               zones_.end());
  if (zones_.size() == before) {
    return false;
  }
  placements_.erase(
      std::remove_if(placements_.begin(), placements_.end(),
                     [&](const Placement& p) { return p.zoneId == id; }),
      placements_.end());
  return true;
}

bool PhysicalLayoutEngine::removePlacement(const std::string& id) {
  const auto before = placements_.size();
  placements_.erase(
      std::remove_if(placements_.begin(), placements_.end(),
                     [&](const Placement& p) { return p.id == id; }),
      placements_.end());
  return placements_.size() != before;
}

void PhysicalLayoutEngine::clear() noexcept {
  zones_.clear();
  placements_.clear();
}

const std::vector<Zone>& PhysicalLayoutEngine::zones() const noexcept {
  return zones_;
}

const std::vector<Placement>& PhysicalLayoutEngine::placements() const noexcept {
  return placements_;
}

std::optional<Zone> PhysicalLayoutEngine::findZone(const std::string& id) const {
  auto it = std::find_if(zones_.begin(), zones_.end(),
                         [&](const Zone& z) { return z.id == id; });
  if (it == zones_.end()) {
    return std::nullopt;
  }
  return *it;
}

std::optional<Placement> PhysicalLayoutEngine::findPlacement(const std::string& id) const {
  auto it = std::find_if(placements_.begin(), placements_.end(),
                         [&](const Placement& p) { return p.id == id; });
  if (it == placements_.end()) {
    return std::nullopt;
  }
  return *it;
}

std::optional<Placement> PhysicalLayoutEngine::findPlacementForComponent(
    const std::string& componentInstanceId) const {
  auto it = std::find_if(placements_.begin(), placements_.end(),
                         [&](const Placement& p) {
                           return p.componentInstanceId == componentInstanceId;
                         });
  if (it == placements_.end()) {
    return std::nullopt;
  }
  return *it;
}

std::optional<Zone> PhysicalLayoutEngine::zoneForPlacement(const Placement& placement) const {
  return findZone(placement.zoneId);
}

std::vector<diagnostics::Diagnostic> PhysicalLayoutEngine::validate() const {
  std::vector<diagnostics::Diagnostic> out;
  checkBatteryPlacement(out);
  return out;
}

void PhysicalLayoutEngine::checkBatteryPlacement(
    std::vector<diagnostics::Diagnostic>& out) const {
  for (const auto& placement : placements_) {
    if (placement.role != ComponentRole::Battery) {
      continue;
    }
    const auto zone = findZone(placement.zoneId);
    if (!zone.has_value()) {
      diagnostics::Diagnostic d{};
      d.id = "physical_layout.battery_placement.unknown_zone." + placement.id;
      d.severity = diagnostics::DiagnosticSeverity::Error;
      d.category = diagnostics::DiagnosticCategory::PhysicalLayout;
      d.message = "Battery placement " + placement.id +
                  " references unknown zone " + placement.zoneId + ".";
      d.reason =
          "Every placement must live in a defined layout zone so layer "
          "validation rules can run.";
      d.suggestedFix =
          "Add a zone with id " + placement.zoneId +
          " or move this placement to an existing zone.";
      d.affectedNodes = {placement.componentInstanceId};
      d.ruleId = "physical_layout.battery_placement";
      out.push_back(std::move(d));
      continue;
    }
    if (zone->layer == Layer::Bottom) {
      continue;
    }

    diagnostics::Diagnostic d{};
    d.id = "physical_layout.battery_placement." + placement.id;
    d.severity = diagnostics::DiagnosticSeverity::Warning;
    d.category = diagnostics::DiagnosticCategory::PhysicalLayout;
    d.message = std::string("Battery is placed in the ") +
                layerToString(zone->layer) +
                " layer; batteries should live in the bottom layer.";
    d.reason =
        "A battery placed off the bottom layer raises the center of gravity "
        "and increases tip-over risk. Bottom placement also keeps heavy mass "
        "away from electronics and sensors above it.";
    d.suggestedFix =
        "Move the battery placement into a zone whose layer is 'bottom'.";
    d.affectedNodes = {placement.componentInstanceId};
    d.ruleId = "physical_layout.battery_placement";
    out.push_back(std::move(d));
  }
}

} // namespace nexussim::physical
