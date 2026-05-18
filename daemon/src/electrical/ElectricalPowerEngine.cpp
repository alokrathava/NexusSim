#include <nexussim/electrical/ElectricalPowerEngine.hpp>

#include <algorithm>
#include <utility>

namespace nexussim::electrical {

namespace {

// Small absolute tolerance so 3.3V vs 3.30001V isn't flagged.
constexpr double kVoltageEpsilon = 0.05;

} // namespace

double ElectricalPowerEngine::power(double volts, double amps) noexcept {
  return volts * amps;
}

double ElectricalPowerEngine::linearRegulatorLoss(double inputVolts,
                                                  double outputVolts,
                                                  double amps) noexcept {
  const double drop = inputVolts - outputVolts;
  if (drop <= 0.0) {
    return 0.0;
  }
  return drop * amps;
}

ElectricalPowerEngine::ElectricalPowerEngine() = default;

std::string ElectricalPowerEngine::name() const {
  return "ElectricalPowerEngine";
}

core::EngineStatus ElectricalPowerEngine::status() const {
  return core::EngineStatus{
      .name    = name(),
      .state   = core::EngineState::Ready,
      .version = "0.1.0",
      .message = "Electrical Power Engine ready. MVP rules: logic voltage mismatch, common ground."
  };
}

bool ElectricalPowerEngine::setNodeElectrical(NodeElectrical electrical) {
  auto it = std::find_if(nodeElectrical_.begin(), nodeElectrical_.end(),
                         [&](const NodeElectrical& n) {
                           return n.nodeId == electrical.nodeId;
                         });
  if (it != nodeElectrical_.end()) {
    *it = std::move(electrical);
    return false;
  }
  nodeElectrical_.push_back(std::move(electrical));
  return true;
}

void ElectricalPowerEngine::clearNodeElectrical() noexcept {
  nodeElectrical_.clear();
}

std::vector<diagnostics::Diagnostic> ElectricalPowerEngine::validate(
    const graph::HardwareGraphEngine& graph) const {
  std::vector<diagnostics::Diagnostic> out;
  checkLogicVoltageMismatch(graph, out);
  checkCommonGround(graph, out);
  return out;
}

void ElectricalPowerEngine::checkLogicVoltageMismatch(
    const graph::HardwareGraphEngine& graph,
    std::vector<diagnostics::Diagnostic>& out) const {
  const auto lookup = [&](const std::string& nodeId) -> const NodeElectrical* {
    auto it = std::find_if(nodeElectrical_.begin(), nodeElectrical_.end(),
                           [&](const NodeElectrical& n) {
                             return n.nodeId == nodeId;
                           });
    return it == nodeElectrical_.end() ? nullptr : &*it;
  };

  for (const auto& conn : graph.connections()) {
    if (conn.type != graph::ConnectionType::Wire) {
      continue;
    }
    const auto* from = lookup(conn.fromNodeId);
    const auto* to = lookup(conn.toNodeId);
    if (from == nullptr || to == nullptr) {
      continue;
    }
    if (from->signalOutputVolts <= 0.0 || to->signalInputToleranceVolts <= 0.0) {
      continue;
    }
    if (from->signalOutputVolts <= to->signalInputToleranceVolts + kVoltageEpsilon) {
      continue;
    }

    diagnostics::Diagnostic d{};
    d.id = "electrical.logic_voltage_mismatch." + conn.id;
    d.severity = diagnostics::DiagnosticSeverity::Warning;
    d.category = diagnostics::DiagnosticCategory::Power;
    d.message = "Logic-level mismatch: " + conn.fromNodeId + " outputs " +
                std::to_string(from->signalOutputVolts) + "V but " +
                conn.toNodeId + " GPIO tolerates only " +
                std::to_string(to->signalInputToleranceVolts) + "V.";
    d.reason =
        "Driving a higher-voltage signal into a lower-voltage tolerant GPIO "
        "can damage the input pin.";
    d.suggestedFix =
        "Add a voltage divider or logic level shifter between " +
        conn.fromNodeId + " and " + conn.toNodeId + ".";
    d.affectedNodes = {conn.fromNodeId, conn.toNodeId};
    d.affectedConnections = {conn.id};
    d.ruleId = "electrical.logic_voltage_mismatch";
    out.push_back(std::move(d));
  }
}

void ElectricalPowerEngine::checkCommonGround(
    const graph::HardwareGraphEngine& graph,
    std::vector<diagnostics::Diagnostic>& out) const {
  const auto& connections = graph.connections();
  const bool anyWires = std::any_of(
      connections.begin(), connections.end(),
      [](const graph::HardwareConnection& c) {
        return c.type == graph::ConnectionType::Wire;
      });
  if (!anyWires) {
    return;
  }
  if (graph.hasCommonGround()) {
    return;
  }

  diagnostics::Diagnostic d{};
  d.id = "electrical.common_ground_missing";
  d.severity = diagnostics::DiagnosticSeverity::Error;
  d.category = diagnostics::DiagnosticCategory::Power;
  d.message = "No ground connection found in the hardware graph.";
  d.reason =
      "Components communicating over signal wires require a shared ground "
      "reference. Without it, logic levels are undefined and circuits may be "
      "damaged.";
  d.suggestedFix =
      "Add at least one ground-type connection between all powered "
      "components and the main ground rail.";
  d.ruleId = "electrical.common_ground_missing";
  out.push_back(std::move(d));
}

} // namespace nexussim::electrical
