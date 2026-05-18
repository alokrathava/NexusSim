#include <nexussim/electrical/ElectricalEngine.hpp>

#include <algorithm>
#include <filesystem>

namespace nexussim::electrical {

ElectricalEngine::ElectricalEngine() = default;

ElectricalEngine::ElectricalEngine(const registry::ComponentRegistryEngine* registry)
    : registry_(registry) {}

std::string ElectricalEngine::name() const {
  return "ElectricalEngine";
}

core::EngineStatus ElectricalEngine::status() const {
  return core::EngineStatus{
      .name    = name(),
      .state   = core::EngineState::Ready,
      .version = "0.1.0",
      .message = "ElectricalEngine ready. "
                 "Owns schematic, nets, topology, and electrical validation."
  };
}

void ElectricalEngine::setRegistry(
    const registry::ComponentRegistryEngine* registry) noexcept {
  registry_ = registry;
}

// ── Project lifecycle ─────────────────────────────────────────────────────────

ElectricalLoadResult ElectricalEngine::loadProject(
    const std::filesystem::path& projectRoot) {
  if (projectRoot.empty()) {
    return ElectricalLoadResult::err("ELEC_MISSING_PATH",
        "Project root path is empty.");
  }

  std::error_code ec;
  if (!std::filesystem::exists(projectRoot, ec)) {
    return ElectricalLoadResult::err("ELEC_PROJECT_NOT_FOUND",
        "Project root does not exist: " + projectRoot.string());
  }

  const auto hardwareDir = projectRoot / "hardware";
  schematicPath_ = hardwareDir / "schematic.json";
  topologyPath_  = hardwareDir / "topology.json";

  schematic_.clear();
  graph_.clear();

  auto schResult = schematic_.load(schematicPath_);
  if (!schResult.success) return schResult;

  auto topoResult = graph_.load(topologyPath_);
  if (!topoResult.success) return topoResult;

  return ElectricalLoadResult::ok();
}

// ── Component management ──────────────────────────────────────────────────────

ElectricalMutationResult ElectricalEngine::addComponent(
    const AddElectricalComponentRequest& request) {
  auto result = schematic_.addComponent(ElectricalComponentInstance{
      request.instanceId,
      request.componentId,
      request.displayName});
  if (!result.success) return result;

  // Mirror in the topology graph.
  graph_.addNode(TopologyNode{request.instanceId, request.componentId});
  return ElectricalMutationResult::ok();
}

ElectricalMutationResult ElectricalEngine::removeComponent(
    const std::string& instanceId) {
  auto result = schematic_.removeComponent(instanceId);
  if (!result.success) return result;
  graph_.removeNode(instanceId);
  return ElectricalMutationResult::ok();
}

// ── Net / pin-connection management ──────────────────────────────────────────

ElectricalMutationResult ElectricalEngine::connectPins(
    const ConnectPinsRequest& request) {
  if (request.from.instanceId.empty() || request.from.pin.empty() ||
      request.to.instanceId.empty()   || request.to.pin.empty()) {
    return ElectricalMutationResult::err("ELEC_INVALID_REQUEST",
        "ConnectPinsRequest: both from and to must specify instanceId and pin.");
  }

  const std::string netType =
      request.netType.empty() ? "signal" : request.netType;
  const std::string netId = request.netId.empty()
      ? ("net-" + request.from.instanceId + "-" + request.from.pin +
         "-" + request.to.instanceId + "-" + request.to.pin)
      : request.netId;
  const std::string netName = request.netName.empty() ? netId : request.netName;

  // Create the net if it does not already exist.
  if (!schematic_.findNet(netId).has_value()) {
    ElectricalNet net;
    net.netId = netId;
    net.name  = netName;
    net.type  = netType;
    auto addResult = schematic_.addNet(std::move(net));
    if (!addResult.success) return addResult;
  }

  auto r1 = schematic_.addConnectionToNet(netId, request.from);
  if (!r1.success) return r1;

  auto r2 = schematic_.addConnectionToNet(netId, request.to);
  if (!r2.success) {
    schematic_.removeConnectionFromNet(netId, request.from);
    return r2;
  }

  graph_.addConnection(TopologyConnection{
      request.from.instanceId, request.to.instanceId, netType});

  return ElectricalMutationResult::ok();
}

ElectricalMutationResult ElectricalEngine::disconnectPins(
    const DisconnectPinsRequest& request) {
  return schematic_.removeConnectionFromNet(request.netId, request.pinRef);
}

// ── Validation ────────────────────────────────────────────────────────────────

ElectricalValidationResult ElectricalEngine::validate() const {
  ElectricalValidationResult result;
  result.diagnostics = validator_.validate(schematic_, registry_);
  result.valid = std::none_of(result.diagnostics.begin(), result.diagnostics.end(),
      [](const ElectricalDiagnostic& d) {
        return d.severity == ElectricalDiagnosticSeverity::Error;
      });
  return result;
}

// ── Persistence ───────────────────────────────────────────────────────────────

ElectricalSaveResult ElectricalEngine::save() {
  if (schematicPath_.empty() || topologyPath_.empty()) {
    return ElectricalSaveResult::err("ELEC_NOT_LOADED",
        "No project loaded. Call loadProject() before save().");
  }

  auto r1 = schematic_.save(schematicPath_);
  if (!r1.success) return r1;

  return graph_.save(topologyPath_);
}

// ── Query ─────────────────────────────────────────────────────────────────────

std::vector<ElectricalNet> ElectricalEngine::listNets() const {
  return schematic_.nets();
}

std::vector<ElectricalComponentInstance> ElectricalEngine::listComponents() const {
  return schematic_.components();
}

} // namespace nexussim::electrical
