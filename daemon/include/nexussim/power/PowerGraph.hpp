#pragma once

#include <nexussim/power/PowerTypes.hpp>
#include <nexussim/registry/ComponentRegistryEngine.hpp>

#include <filesystem>
#include <string>
#include <vector>

namespace nexussim::power {

// Builds and owns the in-memory power graph from a loaded project.
//
// Populated by reading hardware/schematic.json and enriching each component
// instance with metadata from the ComponentRegistryEngine. Components are
// classified into: power sources, voltage rails, consumers, and regulators.
//
// SchematicStore dependency is in the .cpp only — not exposed in the header.
class PowerGraph {
public:
  // Load project schematic and build the power graph.
  // A missing schematic.json is treated as an empty project (not an error).
  PowerLoadResult load(const std::filesystem::path& projectRoot,
                       const registry::ComponentRegistryEngine* registry);

  void clear() noexcept;

  const std::vector<PowerSource>&   sources()           const noexcept;
  const std::vector<VoltageRail>&   rails()             const noexcept;
  const std::vector<PowerConsumer>& consumers()         const noexcept;
  const std::vector<Regulator>&     regulators()        const noexcept;
  // Instance IDs of components not found in the registry (unknown metadata).
  const std::vector<std::string>&   unknownComponents() const noexcept;

  bool hasAnyComponents() const noexcept;
  bool hasSchematicNets() const noexcept;
  bool hasGroundNet()     const noexcept;

private:
  std::vector<PowerSource>   sources_;
  std::vector<VoltageRail>   rails_;
  std::vector<PowerConsumer> consumers_;
  std::vector<Regulator>     regulators_;
  std::vector<std::string>   unknownComponents_;
  bool hasSchematicNets_{false};
  bool hasGroundNet_{false};
};

} // namespace nexussim::power
