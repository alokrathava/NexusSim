#pragma once

#include <nexussim/core/EngineStatus.hpp>

#include <optional>
#include <string>
#include <vector>

namespace nexussim::graph {

enum class ConnectionType {
  Wire,
  Power,
  Ground
};

const char* connectionTypeToString(ConnectionType type) noexcept;

// A node represents a placed instance of a component definition in the
// hardware graph (e.g. an ESP32 board, an LED, an HC-SR04 sensor).
struct HardwareNode {
  std::string id;            // instance id, e.g. "esp32_1"
  std::string componentId;   // component definition id, e.g. "board.esp32.devkit"
  std::string label;         // optional human label
};

// A connection links two pins on two nodes. fromPinId / toPinId may be
// empty for board-level power/ground rails.
struct HardwareConnection {
  std::string id;
  std::string fromNodeId;
  std::string fromPinId;
  std::string toNodeId;
  std::string toPinId;
  ConnectionType type{ConnectionType::Wire};
};

// Authoritative Hardware Graph Engine.
//
// Owns the runtime hardware graph (boards, sensors, actuators, pins, wires,
// power rails, ground, component instances). Provides query primitives that
// downstream validation engines (electrical, physical, thermal) consume.
class HardwareGraphEngine {
public:
  HardwareGraphEngine();

  core::EngineStatus status() const;
  std::string name() const;

  // Mutation. Rejects duplicate ids by returning false.
  bool addNode(HardwareNode node);
  bool addConnection(HardwareConnection connection);

  // Removal. Returns true if anything was removed. Removing a node also
  // removes any connections that reference it.
  bool removeNode(const std::string& id);
  bool removeConnection(const std::string& id);

  void clear() noexcept;

  // Query.
  const std::vector<HardwareNode>& nodes() const noexcept;
  const std::vector<HardwareConnection>& connections() const noexcept;
  std::size_t nodeCount() const noexcept;
  std::size_t connectionCount() const noexcept;

  std::optional<HardwareNode> findNode(const std::string& id) const;
  std::optional<HardwareConnection> findConnection(const std::string& id) const;

  // All connections touching a given node id (either endpoint).
  std::vector<HardwareConnection> connectionsForNode(const std::string& nodeId) const;

  // True if at least one Ground connection exists in the graph.
  bool hasCommonGround() const noexcept;

private:
  std::vector<HardwareNode> nodes_;
  std::vector<HardwareConnection> connections_;
};

} // namespace nexussim::graph
