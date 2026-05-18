#include <nexussim/graph/HardwareGraphEngine.hpp>

#include <algorithm>
#include <utility>

namespace nexussim::graph {

const char* connectionTypeToString(ConnectionType type) noexcept {
  switch (type) {
    case ConnectionType::Wire:   return "wire";
    case ConnectionType::Power:  return "power";
    case ConnectionType::Ground: return "ground";
  }
  return "unknown";
}

HardwareGraphEngine::HardwareGraphEngine() = default;

std::string HardwareGraphEngine::name() const {
  return "HardwareGraphEngine";
}

core::EngineStatus HardwareGraphEngine::status() const {
  return core::EngineStatus{
      .name    = name(),
      .state   = core::EngineState::Ready,
      .version = "0.1.0",
      .message = "Hardware Graph Engine ready. Owns nodes and connections."
  };
}

bool HardwareGraphEngine::addNode(HardwareNode node) {
  if (node.id.empty() || findNode(node.id).has_value()) {
    return false;
  }
  nodes_.push_back(std::move(node));
  return true;
}

bool HardwareGraphEngine::addConnection(HardwareConnection connection) {
  if (connection.id.empty() || findConnection(connection.id).has_value()) {
    return false;
  }
  connections_.push_back(std::move(connection));
  return true;
}

bool HardwareGraphEngine::removeNode(const std::string& id) {
  const auto before = nodes_.size();
  nodes_.erase(std::remove_if(nodes_.begin(), nodes_.end(),
                              [&](const HardwareNode& n) { return n.id == id; }),
               nodes_.end());
  if (nodes_.size() == before) {
    return false;
  }
  connections_.erase(
      std::remove_if(connections_.begin(), connections_.end(),
                     [&](const HardwareConnection& c) {
                       return c.fromNodeId == id || c.toNodeId == id;
                     }),
      connections_.end());
  return true;
}

bool HardwareGraphEngine::removeConnection(const std::string& id) {
  const auto before = connections_.size();
  connections_.erase(
      std::remove_if(connections_.begin(), connections_.end(),
                     [&](const HardwareConnection& c) { return c.id == id; }),
      connections_.end());
  return connections_.size() != before;
}

void HardwareGraphEngine::clear() noexcept {
  nodes_.clear();
  connections_.clear();
}

const std::vector<HardwareNode>& HardwareGraphEngine::nodes() const noexcept {
  return nodes_;
}

const std::vector<HardwareConnection>& HardwareGraphEngine::connections() const noexcept {
  return connections_;
}

std::size_t HardwareGraphEngine::nodeCount() const noexcept {
  return nodes_.size();
}

std::size_t HardwareGraphEngine::connectionCount() const noexcept {
  return connections_.size();
}

std::optional<HardwareNode> HardwareGraphEngine::findNode(const std::string& id) const {
  auto it = std::find_if(nodes_.begin(), nodes_.end(),
                         [&](const HardwareNode& n) { return n.id == id; });
  if (it == nodes_.end()) {
    return std::nullopt;
  }
  return *it;
}

std::optional<HardwareConnection> HardwareGraphEngine::findConnection(const std::string& id) const {
  auto it = std::find_if(connections_.begin(), connections_.end(),
                         [&](const HardwareConnection& c) { return c.id == id; });
  if (it == connections_.end()) {
    return std::nullopt;
  }
  return *it;
}

std::vector<HardwareConnection> HardwareGraphEngine::connectionsForNode(const std::string& nodeId) const {
  std::vector<HardwareConnection> out;
  std::copy_if(connections_.begin(), connections_.end(),
               std::back_inserter(out),
               [&](const HardwareConnection& c) {
                 return c.fromNodeId == nodeId || c.toNodeId == nodeId;
               });
  return out;
}

bool HardwareGraphEngine::hasCommonGround() const noexcept {
  return std::any_of(connections_.begin(), connections_.end(),
                     [](const HardwareConnection& c) {
                       return c.type == ConnectionType::Ground;
                     });
}

} // namespace nexussim::graph
