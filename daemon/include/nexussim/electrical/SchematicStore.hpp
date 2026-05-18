#pragma once

#include <nexussim/electrical/ElectricalTypes.hpp>

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace nexussim::electrical {

// Owns the in-memory schematic: component instances and nets.
// Persists to/from workspace/hardware/schematic.json.
class SchematicStore {
public:
  ElectricalLoadResult load(const std::filesystem::path& schematicPath);
  ElectricalSaveResult save(const std::filesystem::path& schematicPath) const;

  // Component instance management.
  ElectricalMutationResult addComponent(const ElectricalComponentInstance& instance);
  ElectricalMutationResult removeComponent(const std::string& instanceId);
  bool hasComponent(const std::string& instanceId) const noexcept;

  // Net management.
  ElectricalMutationResult addNet(ElectricalNet net);
  ElectricalMutationResult removeNet(const std::string& netId);

  // Pin-connection management within a net.
  ElectricalMutationResult addConnectionToNet(const std::string& netId,
                                              ElectricalPinRef pinRef);
  ElectricalMutationResult removeConnectionFromNet(const std::string& netId,
                                                   const ElectricalPinRef& pinRef);

  const std::vector<ElectricalComponentInstance>& components() const noexcept;
  const std::vector<ElectricalNet>& nets() const noexcept;
  std::optional<ElectricalNet> findNet(const std::string& netId) const;

  void clear() noexcept;

private:
  std::string schemaVersion_{"1.0.0"};
  std::vector<ElectricalComponentInstance> components_;
  std::vector<ElectricalNet> nets_;
};

} // namespace nexussim::electrical
