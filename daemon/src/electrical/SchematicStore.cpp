#include <nexussim/electrical/SchematicStore.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>

namespace nexussim::electrical {

namespace {

bool pinRefEquals(const ElectricalPinRef& a, const ElectricalPinRef& b) noexcept {
  return a.instanceId == b.instanceId && a.pin == b.pin;
}

} // namespace

// ── Persistence ───────────────────────────────────────────────────────────────

ElectricalLoadResult SchematicStore::load(const std::filesystem::path& schematicPath) {
  if (schematicPath.empty()) {
    return ElectricalLoadResult::err("ELEC_MISSING_PATH", "Schematic path is empty.");
  }

  std::error_code ec;
  if (!std::filesystem::exists(schematicPath, ec)) {
    // Fresh project — start with an empty store; not an error.
    return ElectricalLoadResult::ok();
  }

  std::ifstream f(schematicPath);
  if (!f) {
    return ElectricalLoadResult::err("ELEC_OPEN_FAILED",
        "Failed to open schematic file: " + schematicPath.string());
  }

  nlohmann::json j;
  try {
    f >> j;
  } catch (const nlohmann::json::parse_error& ex) {
    return ElectricalLoadResult::err("ELEC_PARSE_ERROR",
        std::string("Failed to parse schematic JSON: ") + ex.what());
  }

  if (!j.is_object()) {
    return ElectricalLoadResult::err("ELEC_INVALID_SCHEMA",
        "Schematic JSON root must be an object.");
  }

  schemaVersion_ = j.value("schemaVersion", "1.0.0");

  components_.clear();
  if (j.contains("components") && j["components"].is_array()) {
    for (const auto& cj : j["components"]) {
      if (!cj.is_object()) continue;
      ElectricalComponentInstance inst;
      inst.instanceId  = cj.value("instanceId",  "");
      inst.componentId = cj.value("componentId", "");
      inst.displayName = cj.value("displayName", "");
      if (!inst.instanceId.empty() && !inst.componentId.empty()) {
        components_.push_back(std::move(inst));
      }
    }
  }

  nets_.clear();
  if (j.contains("nets") && j["nets"].is_array()) {
    for (const auto& nj : j["nets"]) {
      if (!nj.is_object()) continue;
      ElectricalNet net;
      net.netId = nj.value("netId", "");
      net.name  = nj.value("name",  "");
      net.type  = nj.value("type",  "signal");
      if (nj.contains("connections") && nj["connections"].is_array()) {
        for (const auto& rj : nj["connections"]) {
          if (!rj.is_object()) continue;
          ElectricalPinRef ref;
          ref.instanceId = rj.value("instanceId", "");
          ref.pin        = rj.value("pin",        "");
          if (!ref.instanceId.empty() && !ref.pin.empty()) {
            net.connections.push_back(std::move(ref));
          }
        }
      }
      if (!net.netId.empty()) {
        nets_.push_back(std::move(net));
      }
    }
  }

  return ElectricalLoadResult::ok();
}

ElectricalSaveResult SchematicStore::save(const std::filesystem::path& schematicPath) const {
  if (schematicPath.empty()) {
    return ElectricalSaveResult::err("ELEC_MISSING_PATH", "Schematic path is empty.");
  }

  nlohmann::json j;
  j["schemaVersion"] = schemaVersion_;

  nlohmann::json comps = nlohmann::json::array();
  for (const auto& inst : components_) {
    nlohmann::json ci;
    ci["instanceId"]  = inst.instanceId;
    ci["componentId"] = inst.componentId;
    ci["displayName"] = inst.displayName;
    comps.push_back(std::move(ci));
  }
  j["components"] = std::move(comps);

  nlohmann::json netsJson = nlohmann::json::array();
  for (const auto& net : nets_) {
    nlohmann::json ni;
    ni["netId"] = net.netId;
    ni["name"]  = net.name;
    ni["type"]  = net.type;
    nlohmann::json conns = nlohmann::json::array();
    for (const auto& ref : net.connections) {
      nlohmann::json ri;
      ri["instanceId"] = ref.instanceId;
      ri["pin"]        = ref.pin;
      conns.push_back(std::move(ri));
    }
    ni["connections"] = std::move(conns);
    netsJson.push_back(std::move(ni));
  }
  j["nets"] = std::move(netsJson);

  std::ofstream f(schematicPath);
  if (!f) {
    return ElectricalSaveResult::err("ELEC_WRITE_FAILED",
        "Failed to open schematic for writing: " + schematicPath.string());
  }
  f << j.dump(2);

  return ElectricalSaveResult::ok();
}

// ── Component management ──────────────────────────────────────────────────────

ElectricalMutationResult SchematicStore::addComponent(
    const ElectricalComponentInstance& instance) {
  if (instance.instanceId.empty()) {
    return ElectricalMutationResult::err("ELEC_INVALID_COMPONENT",
        "Component instanceId must not be empty.");
  }
  if (instance.componentId.empty()) {
    return ElectricalMutationResult::err("ELEC_INVALID_COMPONENT",
        "Component componentId must not be empty.");
  }
  if (hasComponent(instance.instanceId)) {
    return ElectricalMutationResult::err("ELEC_DUPLICATE_INSTANCE",
        "Component instance already exists: " + instance.instanceId);
  }
  components_.push_back(instance);
  return ElectricalMutationResult::ok();
}

ElectricalMutationResult SchematicStore::removeComponent(const std::string& instanceId) {
  const auto it = std::find_if(components_.begin(), components_.end(),
      [&](const ElectricalComponentInstance& c) { return c.instanceId == instanceId; });
  if (it == components_.end()) {
    return ElectricalMutationResult::err("ELEC_MISSING_COMPONENT",
        "Component instance not found: " + instanceId);
  }
  components_.erase(it);

  // Remove all net connections that reference this instance.
  for (auto& net : nets_) {
    net.connections.erase(
        std::remove_if(net.connections.begin(), net.connections.end(),
            [&](const ElectricalPinRef& r) { return r.instanceId == instanceId; }),
        net.connections.end());
  }
  return ElectricalMutationResult::ok();
}

bool SchematicStore::hasComponent(const std::string& instanceId) const noexcept {
  return std::any_of(components_.begin(), components_.end(),
      [&](const ElectricalComponentInstance& c) { return c.instanceId == instanceId; });
}

// ── Net management ────────────────────────────────────────────────────────────

ElectricalMutationResult SchematicStore::addNet(ElectricalNet net) {
  if (net.netId.empty()) {
    return ElectricalMutationResult::err("ELEC_INVALID_NET",
        "Net netId must not be empty.");
  }
  const bool exists = std::any_of(nets_.begin(), nets_.end(),
      [&](const ElectricalNet& n) { return n.netId == net.netId; });
  if (exists) {
    return ElectricalMutationResult::err("ELEC_DUPLICATE_NET",
        "Net already exists: " + net.netId);
  }
  nets_.push_back(std::move(net));
  return ElectricalMutationResult::ok();
}

ElectricalMutationResult SchematicStore::removeNet(const std::string& netId) {
  const auto it = std::find_if(nets_.begin(), nets_.end(),
      [&](const ElectricalNet& n) { return n.netId == netId; });
  if (it == nets_.end()) {
    return ElectricalMutationResult::err("ELEC_MISSING_NET",
        "Net not found: " + netId);
  }
  nets_.erase(it);
  return ElectricalMutationResult::ok();
}

ElectricalMutationResult SchematicStore::addConnectionToNet(const std::string& netId,
                                                             ElectricalPinRef pinRef) {
  const auto it = std::find_if(nets_.begin(), nets_.end(),
      [&](const ElectricalNet& n) { return n.netId == netId; });
  if (it == nets_.end()) {
    return ElectricalMutationResult::err("ELEC_MISSING_NET",
        "Net not found: " + netId);
  }
  const bool dup = std::any_of(it->connections.begin(), it->connections.end(),
      [&](const ElectricalPinRef& r) { return pinRefEquals(r, pinRef); });
  if (dup) {
    return ElectricalMutationResult::err("ELEC_DUPLICATE_CONNECTION",
        "Pin '" + pinRef.pin + "' on '" + pinRef.instanceId +
            "' is already connected to net '" + netId + "'.");
  }
  it->connections.push_back(std::move(pinRef));
  return ElectricalMutationResult::ok();
}

ElectricalMutationResult SchematicStore::removeConnectionFromNet(
    const std::string& netId, const ElectricalPinRef& pinRef) {
  const auto it = std::find_if(nets_.begin(), nets_.end(),
      [&](const ElectricalNet& n) { return n.netId == netId; });
  if (it == nets_.end()) {
    return ElectricalMutationResult::err("ELEC_MISSING_NET",
        "Net not found: " + netId);
  }
  const auto pit = std::find_if(it->connections.begin(), it->connections.end(),
      [&](const ElectricalPinRef& r) { return pinRefEquals(r, pinRef); });
  if (pit == it->connections.end()) {
    return ElectricalMutationResult::err("ELEC_MISSING_CONNECTION",
        "Pin '" + pinRef.pin + "' on '" + pinRef.instanceId +
            "' not found in net '" + netId + "'.");
  }
  it->connections.erase(pit);
  return ElectricalMutationResult::ok();
}

// ── Query ─────────────────────────────────────────────────────────────────────

const std::vector<ElectricalComponentInstance>& SchematicStore::components() const noexcept {
  return components_;
}

const std::vector<ElectricalNet>& SchematicStore::nets() const noexcept {
  return nets_;
}

std::optional<ElectricalNet> SchematicStore::findNet(const std::string& netId) const {
  const auto it = std::find_if(nets_.begin(), nets_.end(),
      [&](const ElectricalNet& n) { return n.netId == netId; });
  if (it == nets_.end()) return std::nullopt;
  return *it;
}

void SchematicStore::clear() noexcept {
  components_.clear();
  nets_.clear();
}

} // namespace nexussim::electrical
