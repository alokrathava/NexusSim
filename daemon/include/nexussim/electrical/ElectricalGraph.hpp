#pragma once

#include <nexussim/electrical/ElectricalTypes.hpp>

#include <filesystem>
#include <string>
#include <vector>

namespace nexussim::electrical {

struct TopologyNode {
  std::string nodeId;
  std::string componentId;
};

struct TopologyConnection {
  std::string from;
  std::string to;
  std::string kind;  // "signal", "power", "ground", "gpio", "i2c", "spi", "uart"
};

// Owns the topology graph. Persists to/from workspace/hardware/topology.json.
class ElectricalGraph {
public:
  ElectricalLoadResult load(const std::filesystem::path& topologyPath);
  ElectricalSaveResult save(const std::filesystem::path& topologyPath) const;

  // Returns false if a node with the same nodeId already exists.
  bool addNode(TopologyNode node);
  // Removes the node and any connections that reference it.
  bool removeNode(const std::string& nodeId);
  void addConnection(TopologyConnection conn);

  const std::vector<TopologyNode>& nodes() const noexcept;
  const std::vector<TopologyConnection>& connections() const noexcept;
  bool hasNode(const std::string& nodeId) const noexcept;

  void clear() noexcept;

private:
  std::string schemaVersion_{"1.0.0"};
  std::vector<TopologyNode> nodes_;
  std::vector<TopologyConnection> connections_;
};

} // namespace nexussim::electrical
