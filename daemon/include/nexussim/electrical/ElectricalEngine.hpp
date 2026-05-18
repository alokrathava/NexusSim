#pragma once

#include <nexussim/core/EngineStatus.hpp>
#include <nexussim/electrical/ElectricalGraph.hpp>
#include <nexussim/electrical/ElectricalTypes.hpp>
#include <nexussim/electrical/ElectricalValidator.hpp>
#include <nexussim/electrical/SchematicStore.hpp>
#include <nexussim/registry/ComponentRegistryEngine.hpp>

#include <filesystem>
#include <vector>

namespace nexussim::electrical {

// Authoritative ElectricalEngine for NexusSim.
//
// Owns the schematic (component instances + nets) and topology graph for a
// project. Validates pin compatibility, voltage levels, interface protocols,
// and missing power/ground rails. Produces structured diagnostics for the
// Problems Panel.
//
// Architecture position:
//   ProjectEngine → ElectricalEngine ← ComponentRegistryEngine
//                         ↓
//              schematic.json  topology.json
//                         ↓
//              DiagnosticsEngine / PowerEngine (future)
class ElectricalEngine {
public:
  ElectricalEngine();
  explicit ElectricalEngine(const registry::ComponentRegistryEngine* registry);

  core::EngineStatus status() const;
  std::string name() const;

  // Attach or replace the component registry used for validation and pin
  // resolution. Does not take ownership; the registry must outlive this engine.
  void setRegistry(const registry::ComponentRegistryEngine* registry) noexcept;

  // Load schematic.json and topology.json from <projectRoot>/hardware/.
  // Missing files are treated as empty (fresh project). Returns an error only
  // for malformed JSON or inaccessible paths.
  ElectricalLoadResult loadProject(const std::filesystem::path& projectRoot);

  // ── Component instance management ────────────────────────────────────────
  ElectricalMutationResult addComponent(const AddElectricalComponentRequest& request);
  ElectricalMutationResult removeComponent(const std::string& instanceId);

  // ── Net / pin-connection management ──────────────────────────────────────
  // connectPins creates the net if netId is new, then adds both pin references.
  ElectricalMutationResult connectPins(const ConnectPinsRequest& request);
  // disconnectPins removes a single pin reference from a net.
  ElectricalMutationResult disconnectPins(const DisconnectPinsRequest& request);

  // ── Validation ────────────────────────────────────────────────────────────
  ElectricalValidationResult validate() const;

  // ── Persistence ───────────────────────────────────────────────────────────
  // Persist schematic.json and topology.json back to disk.
  // Requires loadProject() to have been called first.
  ElectricalSaveResult save();

  // ── Read-only accessors ───────────────────────────────────────────────────
  std::vector<ElectricalNet> listNets() const;
  std::vector<ElectricalComponentInstance> listComponents() const;

private:
  std::filesystem::path schematicPath_;
  std::filesystem::path topologyPath_;
  SchematicStore schematic_;
  ElectricalGraph graph_;
  ElectricalValidator validator_;
  const registry::ComponentRegistryEngine* registry_{nullptr};
};

} // namespace nexussim::electrical
