#include <nexussim/electrical/ElectricalGraph.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>

namespace nexussim::electrical {

// ── Persistence ───────────────────────────────────────────────────────────────

ElectricalLoadResult ElectricalGraph::load(const std::filesystem::path& topologyPath) {
  if (topologyPath.empty()) {
    return ElectricalLoadResult::err("ELEC_MISSING_PATH", "Topology path is empty.");
  }

  std::error_code ec;
  if (!std::filesystem::exists(topologyPath, ec)) {
    // Fresh project — start empty; not an error.
    return ElectricalLoadResult::ok();
  }

  std::ifstream f(topologyPath);
  if (!f) {
    return ElectricalLoadResult::err("ELEC_OPEN_FAILED",
        "Failed to open topology file: " + topologyPath.string());
  }

  nlohmann::json j;
  try {
    f >> j;
  } catch (const nlohmann::json::parse_error& ex) {
    return ElectricalLoadResult::err("ELEC_PARSE_ERROR",
        std::string("Failed to parse topology JSON: ") + ex.what());
  }

  if (!j.is_object()) {
    return ElectricalLoadResult::err("ELEC_INVALID_SCHEMA",
        "Topology JSON root must be an object.");
  }

  schemaVersion_ = j.value("schemaVersion", "1.0.0");

  nodes_.clear();
  if (j.contains("nodes") && j["nodes"].is_array()) {
    for (const auto& nj : j["nodes"]) {
      if (!nj.is_object()) continue;
      TopologyNode node;
      node.nodeId      = nj.value("nodeId",      "");
      node.componentId = nj.value("componentId", "");
      if (!node.nodeId.empty()) {
        nodes_.push_back(std::move(node));
      }
    }
  }

  connections_.clear();
  if (j.contains("connections") && j["connections"].is_array()) {
    for (const auto& cj : j["connections"]) {
      if (!cj.is_object()) continue;
      TopologyConnection conn;
      conn.from = cj.value("from", "");
      conn.to   = cj.value("to",   "");
      conn.kind = cj.value("kind", "");
      if (!conn.from.empty() && !conn.to.empty()) {
        connections_.push_back(std::move(conn));
      }
    }
  }

  return ElectricalLoadResult::ok();
}

ElectricalSaveResult ElectricalGraph::save(const std::filesystem::path& topologyPath) const {
  if (topologyPath.empty()) {
    return ElectricalSaveResult::err("ELEC_MISSING_PATH", "Topology path is empty.");
  }

  nlohmann::json j;
  j["schemaVersion"] = schemaVersion_;

  nlohmann::json nodesJson = nlohmann::json::array();
  for (const auto& node : nodes_) {
    nlohmann::json ni;
    ni["nodeId"]      = node.nodeId;
    ni["componentId"] = node.componentId;
    nodesJson.push_back(std::move(ni));
  }
  j["nodes"] = std::move(nodesJson);

  nlohmann::json connsJson = nlohmann::json::array();
  for (const auto& conn : connections_) {
    nlohmann::json ci;
    ci["from"] = conn.from;
    ci["to"]   = conn.to;
    ci["kind"] = conn.kind;
    connsJson.push_back(std::move(ci));
  }
  j["connections"] = std::move(connsJson);

  std::ofstream f(topologyPath);
  if (!f) {
    return ElectricalSaveResult::err("ELEC_WRITE_FAILED",
        "Failed to open topology for writing: " + topologyPath.string());
  }
  f << j.dump(2);

  return ElectricalSaveResult::ok();
}

// ── Mutation ──────────────────────────────────────────────────────────────────

bool ElectricalGraph::addNode(TopologyNode node) {
  if (hasNode(node.nodeId)) return false;
  nodes_.push_back(std::move(node));
  return true;
}

bool ElectricalGraph::removeNode(const std::string& nodeId) {
  const auto it = std::find_if(nodes_.begin(), nodes_.end(),
      [&](const TopologyNode& n) { return n.nodeId == nodeId; });
  if (it == nodes_.end()) return false;
  nodes_.erase(it);
  connections_.erase(
      std::remove_if(connections_.begin(), connections_.end(),
          [&](const TopologyConnection& c) {
            return c.from == nodeId || c.to == nodeId;
          }),
      connections_.end());
  return true;
}

void ElectricalGraph::addConnection(TopologyConnection conn) {
  connections_.push_back(std::move(conn));
}

// ── Query ─────────────────────────────────────────────────────────────────────

const std::vector<TopologyNode>& ElectricalGraph::nodes() const noexcept {
  return nodes_;
}

const std::vector<TopologyConnection>& ElectricalGraph::connections() const noexcept {
  return connections_;
}

bool ElectricalGraph::hasNode(const std::string& nodeId) const noexcept {
  return std::any_of(nodes_.begin(), nodes_.end(),
      [&](const TopologyNode& n) { return n.nodeId == nodeId; });
}

void ElectricalGraph::clear() noexcept {
  nodes_.clear();
  connections_.clear();
}

} // namespace nexussim::electrical
