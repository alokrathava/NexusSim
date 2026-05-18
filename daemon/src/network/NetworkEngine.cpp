#include <nexussim/network/NetworkEngine.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <queue>
#include <string>
#include <system_error>
#include <unordered_map>
#include <unordered_set>

namespace nexussim::network {

using json = nlohmann::json;

// ─── File-scope helpers ───────────────────────────────────────────────────────

namespace {

// Parse a dotted-decimal IPv4 string into a 32-bit integer (host byte order).
// Caller must ensure the string is valid (i.e. isValidIpv4 returned true).
uint32_t parseIpv4(const std::string& ip) noexcept {
    uint32_t result = 0;
    int octet = 0;
    for (char c : ip) {
        if (c == '.') {
            result = (result << 8) | static_cast<uint32_t>(octet & 0xFF);
            octet = 0;
        } else if (c >= '0' && c <= '9') {
            octet = octet * 10 + (c - '0');
        }
    }
    result = (result << 8) | static_cast<uint32_t>(octet & 0xFF);
    return result;
}

} // namespace

// ─── Public API ──────────────────────────────────────────────────────────────

std::string NetworkEngine::name() const { return "NetworkEngine"; }

core::EngineStatus NetworkEngine::status() const {
    return {name(), core::EngineState::Ready, "0.1.0",
            "Virtual network topology engine"};
}

NetworkLoadResult NetworkEngine::loadProject(const std::filesystem::path& projectRoot) {
    projectRoot_ = projectRoot;
    networks_.clear();
    nodes_.clear();

    NetworkLoadResult result;
    const auto netPath = projectRoot / "simulation" / "network.json";

    std::error_code ec;
    if (!std::filesystem::exists(netPath, ec)) {
        // A missing network.json is valid — the project simply has no network config yet.
        result.success = true;
        return result;
    }

    std::ifstream f(netPath);
    if (!f.is_open()) {
        result.errorCode    = "network.file_open_failed";
        result.errorMessage = "Failed to open: " + netPath.string();
        return result;
    }

    json doc;
    try {
        doc = json::parse(f);
    } catch (const json::exception& e) {
        NetworkDiagnostic d;
        d.severity     = NetworkDiagnosticSeverity::Error;
        d.code         = "network.invalid_json";
        d.message      = "network.json contains invalid JSON — topology not loaded.";
        d.reason       = e.what();
        d.suggestedFix = "Fix the JSON syntax and reload the project.";
        result.diagnostics.push_back(std::move(d));
        // A JSON parse error is surfaced as a diagnostic, not a fatal result failure,
        // so the rest of the project can still open.
        result.success = true;
        return result;
    }

    // ── Parse networks array ──────────────────────────────────────────────────

    if (doc.contains("networks") && doc["networks"].is_array()) {
        for (const auto& n : doc["networks"]) {
            VirtualNetwork vn;
            vn.networkId = n.value("networkId", "");
            vn.cidr      = n.value("cidr", "");
            vn.gateway   = n.value("gateway", "");
            vn.type      = networkInterfaceTypeFromString(n.value("type", "unknown"));
            if (!vn.networkId.empty()) {
                networks_.push_back(std::move(vn));
            }
        }
    }

    // ── Parse nodes array ─────────────────────────────────────────────────────

    if (doc.contains("nodes") && doc["nodes"].is_array()) {
        for (const auto& nd : doc["nodes"]) {
            NetworkNode node;
            node.instanceId = nd.value("instanceId", "");
            node.role       = networkNodeRoleFromString(nd.value("role", "unknown"));

            if (nd.contains("interfaces") && nd["interfaces"].is_array()) {
                for (const auto& ifc : nd["interfaces"]) {
                    NetworkInterface ni;
                    ni.name      = ifc.value("name", "");
                    ni.networkId = ifc.value("networkId", "");
                    ni.ip        = ifc.value("ip", "");
                    const std::string ifTypeStr = ifc.value("type", "");
                    if (!ifTypeStr.empty()) {
                        ni.type = networkInterfaceTypeFromString(ifTypeStr);
                    }
                    node.interfaces.push_back(std::move(ni));
                }
            }

            if (!node.instanceId.empty()) {
                nodes_.push_back(std::move(node));
            }
        }
    }

    result.success = true;
    return result;
}

NetworkMutationResult NetworkEngine::addNetwork(const VirtualNetwork& network) {
    NetworkMutationResult result;
    for (const auto& n : networks_) {
        if (n.networkId == network.networkId) {
            result.errorCode    = "network.duplicate_network_id";
            result.errorMessage = "Network ID already exists: " + network.networkId;
            return result;
        }
    }
    networks_.push_back(network);
    result.success = true;
    return result;
}

NetworkMutationResult NetworkEngine::addNode(const NetworkNode& node) {
    NetworkMutationResult result;
    for (const auto& n : nodes_) {
        if (n.instanceId == node.instanceId) {
            result.errorCode    = "network.duplicate_instance_id";
            result.errorMessage = "Node instance ID already exists: " + node.instanceId;
            return result;
        }
    }
    nodes_.push_back(node);
    result.success = true;
    return result;
}

NetworkValidationResult NetworkEngine::validate() const {
    NetworkValidationResult result;
    result.valid = true;

    auto addError = [&](const std::string& code, const std::string& msg,
                        const std::string& reason = {}, const std::string& fix = {},
                        std::optional<std::string> instId = std::nullopt,
                        std::optional<std::string> netId  = std::nullopt) {
        NetworkDiagnostic d;
        d.severity     = NetworkDiagnosticSeverity::Error;
        d.code         = code;
        d.message      = msg;
        d.reason       = reason;
        d.suggestedFix = fix;
        d.instanceId   = instId;
        d.networkId    = netId;
        result.diagnostics.push_back(std::move(d));
        result.valid = false;
    };

    auto addWarning = [&](const std::string& code, const std::string& msg,
                          const std::string& reason = {}, const std::string& fix = {},
                          std::optional<std::string> instId = std::nullopt,
                          std::optional<std::string> netId  = std::nullopt) {
        NetworkDiagnostic d;
        d.severity     = NetworkDiagnosticSeverity::Warning;
        d.code         = code;
        d.message      = msg;
        d.reason       = reason;
        d.suggestedFix = fix;
        d.instanceId   = instId;
        d.networkId    = netId;
        result.diagnostics.push_back(std::move(d));
    };

    // ── Rule 1: Network IDs must be unique ────────────────────────────────────
    {
        std::unordered_set<std::string> seen;
        for (const auto& n : networks_) {
            if (seen.count(n.networkId)) {
                addError("network.duplicate_network_id",
                         "Duplicate network ID: '" + n.networkId + "'.",
                         "Network IDs must be unique within a project.",
                         "Rename or remove the duplicate network.",
                         std::nullopt, n.networkId);
            }
            seen.insert(n.networkId);
        }
    }

    // ── Rule 2: Node instance IDs must be unique ──────────────────────────────
    {
        std::unordered_set<std::string> seen;
        for (const auto& n : nodes_) {
            if (seen.count(n.instanceId)) {
                addError("network.duplicate_instance_id",
                         "Duplicate node instance ID: '" + n.instanceId + "'.",
                         "Node instance IDs must be unique.",
                         "Rename or remove the duplicate node.",
                         n.instanceId);
            }
            seen.insert(n.instanceId);
        }
    }

    // Build lookup sets used by later rules.
    std::unordered_set<std::string> knownNetIds;
    for (const auto& n : networks_) { knownNetIds.insert(n.networkId); }

    // ── Rule 5/7: Per-network CIDR and gateway validation ─────────────────────
    for (const auto& net : networks_) {
        if (!net.cidr.empty() && !isValidCidr(net.cidr)) {
            addError("network.invalid_cidr",
                     "Invalid CIDR '" + net.cidr + "' for network '" + net.networkId + "'.",
                     "CIDR must be in the form x.x.x.x/n where n is 0–32.",
                     "Correct the CIDR notation, e.g. '192.168.10.0/24'.",
                     std::nullopt, net.networkId);
        }

        if (!net.gateway.empty()) {
            if (!isValidIpv4(net.gateway)) {
                addError("network.invalid_gateway_ip",
                         "Invalid gateway IP '" + net.gateway + "' for network '" +
                             net.networkId + "'.",
                         "Gateway must be a valid IPv4 address.",
                         "Correct the gateway address.",
                         std::nullopt, net.networkId);
            } else if (!net.cidr.empty() && isValidCidr(net.cidr) &&
                       !isIpInSubnet(net.gateway, net.cidr)) {
                addError("network.gateway_not_in_subnet",
                         "Gateway '" + net.gateway + "' is not within subnet '" +
                             net.cidr + "' for network '" + net.networkId + "'.",
                         "The gateway address must fall inside the network's CIDR range.",
                         "Use a gateway IP that belongs to the subnet.",
                         std::nullopt, net.networkId);
            }
        }
    }

    // ── Per-node validation (rules 3, 4, 6, 10, 11) ───────────────────────────
    // ip-on-network key → first instance that claimed it
    std::unordered_map<std::string, std::string> ipNetOwner; // "netId::ip" → instanceId

    for (const auto& node : nodes_) {

        // Rule 10: Nodes with no interfaces are unreachable.
        if (node.interfaces.empty()) {
            addWarning("network.unreachable_node",
                       "Node '" + node.instanceId + "' has no network interfaces.",
                       "A node with no interfaces cannot communicate with other nodes.",
                       "Add at least one network interface to this node.",
                       node.instanceId);
            continue;
        }

        bool allBle = true;

        for (const auto& iface : node.interfaces) {
            const NetworkInterfaceType eft = effectiveIfType(iface);

            if (eft != NetworkInterfaceType::BLE) { allBle = false; }

            // Rule 3: Interface network ID must reference a known network.
            if (!iface.networkId.empty() && !knownNetIds.count(iface.networkId)) {
                addError("network.unknown_network_ref",
                         "Interface '" + iface.name + "' on '" + node.instanceId +
                             "' references unknown network '" + iface.networkId + "'.",
                         "The network ID is not defined in the networks list.",
                         "Add the network definition or correct the network ID.",
                         node.instanceId, iface.networkId);
            }

            // Rule 4: IP must be valid IPv4.
            if (!iface.ip.empty() && !isValidIpv4(iface.ip)) {
                addError("network.invalid_ip",
                         "Invalid IP address '" + iface.ip + "' on node '" +
                             node.instanceId + "'.",
                         "IP address does not conform to IPv4 dotted-decimal format.",
                         "Use a valid IPv4 address, e.g. '192.168.10.2'.",
                         node.instanceId);
            }

            // Rule 6: Duplicate IP within the same network is an error.
            if (!iface.ip.empty() && isValidIpv4(iface.ip) && !iface.networkId.empty()) {
                const std::string key = iface.networkId + "::" + iface.ip;
                auto it = ipNetOwner.find(key);
                if (it != ipNetOwner.end()) {
                    addError("network.duplicate_ip",
                             "Duplicate IP '" + iface.ip + "' in network '" +
                                 iface.networkId + "': assigned to '" + it->second +
                                 "' and '" + node.instanceId + "'.",
                             "Two nodes cannot share the same IP on the same network.",
                             "Assign a unique IP address to each node.",
                             node.instanceId, iface.networkId);
                } else {
                    ipNetOwner[key] = node.instanceId;
                }
            }
        }

        // Rule 11: BLE-only nodes should not carry IP addresses.
        if (allBle) {
            bool hasIp = false;
            for (const auto& iface : node.interfaces) {
                if (!iface.ip.empty()) { hasIp = true; break; }
            }
            if (hasIp) {
                addWarning("network.ble_ip_node",
                           "Node '" + node.instanceId +
                               "' appears to be BLE-only but has an IP address assigned.",
                           "BLE devices do not typically use IP addressing unless "
                           "connected through a bridge or gateway.",
                           "Remove the IP address or add a non-BLE bridging interface.",
                           node.instanceId);
            }
        }
    }

    // ── Rule 8: Wi-Fi clients must have an AP or router on their network ──────
    for (const auto& node : nodes_) {
        if (node.role != NetworkNodeRole::Client) continue;

        for (const auto& iface : node.interfaces) {
            if (effectiveIfType(iface) != NetworkInterfaceType::WiFi) continue;

            bool hasAp = false;
            for (const auto& other : nodes_) {
                if (other.instanceId == node.instanceId) continue;
                if (other.role != NetworkNodeRole::Router &&
                    other.role != NetworkNodeRole::AccessPoint) continue;
                for (const auto& oIf : other.interfaces) {
                    if (oIf.networkId == iface.networkId) { hasAp = true; break; }
                }
                if (hasAp) break;
            }

            if (!hasAp) {
                addWarning("network.wifi_client_no_ap",
                           "Wi-Fi client '" + node.instanceId + "' on network '" +
                               iface.networkId + "' has no access point or router.",
                           "Wi-Fi clients require a router or AP to communicate.",
                           "Add a router or access point to the '" + iface.networkId +
                               "' network.",
                           node.instanceId, iface.networkId);
            }
        }
    }

    // ── Rule 9: Routers and APs must have at least one interface ─────────────
    for (const auto& node : nodes_) {
        if (node.role != NetworkNodeRole::Router &&
            node.role != NetworkNodeRole::AccessPoint) continue;
        if (node.interfaces.empty()) {
            addWarning("network.router_no_interface",
                       "Router/AP '" + node.instanceId + "' has no interfaces configured.",
                       "A router or access point must expose at least one network interface.",
                       "Add a network interface to this node.",
                       node.instanceId);
        }
    }

    return result;
}

NetworkSaveResult NetworkEngine::save() const {
    NetworkSaveResult result;

    if (projectRoot_.empty()) {
        result.errorCode    = "network.no_project";
        result.errorMessage = "No project loaded. Call loadProject() first.";
        return result;
    }

    const auto simDir = projectRoot_ / "simulation";
    std::error_code ec;
    std::filesystem::create_directories(simDir, ec);
    if (ec) {
        result.errorCode    = "network.mkdir_failed";
        result.errorMessage = "Cannot create simulation directory: " + ec.message();
        return result;
    }

    json doc;
    doc["schemaVersion"] = "1.0.0";

    json networksArr = json::array();
    for (const auto& n : networks_) {
        json obj;
        obj["networkId"] = n.networkId;
        obj["type"]      = networkInterfaceTypeToString(n.type);
        obj["cidr"]      = n.cidr;
        obj["gateway"]   = n.gateway;
        networksArr.push_back(std::move(obj));
    }
    doc["networks"] = std::move(networksArr);

    json nodesArr = json::array();
    for (const auto& nd : nodes_) {
        json obj;
        obj["instanceId"] = nd.instanceId;
        obj["role"]       = networkNodeRoleToString(nd.role);

        json ifacesArr = json::array();
        for (const auto& ifc : nd.interfaces) {
            json ifObj;
            ifObj["name"]      = ifc.name;
            ifObj["networkId"] = ifc.networkId;
            ifObj["ip"]        = ifc.ip;
            if (ifc.type != NetworkInterfaceType::Unknown) {
                ifObj["type"] = networkInterfaceTypeToString(ifc.type);
            }
            ifacesArr.push_back(std::move(ifObj));
        }
        obj["interfaces"] = std::move(ifacesArr);
        nodesArr.push_back(std::move(obj));
    }
    doc["nodes"] = std::move(nodesArr);

    const auto netPath = simDir / "network.json";
    std::ofstream out(netPath);
    if (!out.is_open()) {
        result.errorCode    = "network.write_failed";
        result.errorMessage = "Cannot write to: " + netPath.string();
        return result;
    }
    out << doc.dump(2) << "\n";

    result.success = true;
    return result;
}

std::vector<VirtualNetwork> NetworkEngine::listNetworks() const { return networks_; }
std::vector<NetworkNode>    NetworkEngine::listNodes()    const { return nodes_; }

NetworkPathResult NetworkEngine::resolvePath(const std::string& fromId,
                                              const std::string& toId) const {
    NetworkPathResult result;
    result.path.fromInstanceId = fromId;
    result.path.toInstanceId   = toId;

    // Trivial: same node.
    if (fromId == toId) {
        result.path.hops           = {fromId};
        result.path.reachable      = true;
        result.path.estimatedLatencyMs = 0.0;
        result.success = true;
        return result;
    }

    // Locate source and destination nodes.
    auto findNode = [&](const std::string& id) -> const NetworkNode* {
        for (const auto& n : nodes_) {
            if (n.instanceId == id) return &n;
        }
        return nullptr;
    };

    if (!findNode(fromId)) {
        result.errorCode    = "network.unknown_node";
        result.errorMessage = "Source node not found: " + fromId;
        return result;
    }
    if (!findNode(toId)) {
        result.errorCode    = "network.unknown_node";
        result.errorMessage = "Destination node not found: " + toId;
        return result;
    }

    // Build adjacency list.
    // Two nodes are adjacent when they share at least one networkId across their interfaces.
    struct Edge { std::string neighbor; NetworkInterfaceType ifType; };
    std::unordered_map<std::string, std::vector<Edge>> adj;

    for (std::size_t i = 0; i < nodes_.size(); ++i) {
        for (std::size_t j = i + 1; j < nodes_.size(); ++j) {
            const auto& ni = nodes_[i];
            const auto& nj = nodes_[j];
            for (const auto& ifI : ni.interfaces) {
                if (ifI.networkId.empty()) continue;
                for (const auto& ifJ : nj.interfaces) {
                    if (ifI.networkId != ifJ.networkId) continue;
                    const NetworkInterfaceType eft = effectiveIfType(ifI);
                    adj[ni.instanceId].push_back({nj.instanceId, eft});
                    adj[nj.instanceId].push_back({ni.instanceId, eft});
                }
            }
        }
    }

    // BFS from fromId to toId.
    std::unordered_map<std::string, std::string>            parent;   // node → predecessor
    std::unordered_map<std::string, NetworkInterfaceType>   edgeType; // node → interface type of incoming edge
    std::queue<std::string>                                 q;
    std::unordered_set<std::string>                         visited;

    parent[fromId] = ""; // sentinel: no predecessor for source
    q.push(fromId);
    visited.insert(fromId);

    while (!q.empty()) {
        const std::string cur = q.front();
        q.pop();
        if (cur == toId) break;
        for (const auto& edge : adj[cur]) {
            if (!visited.count(edge.neighbor)) {
                visited.insert(edge.neighbor);
                parent[edge.neighbor]   = cur;
                edgeType[edge.neighbor] = edge.ifType;
                q.push(edge.neighbor);
            }
        }
    }

    // Check reachability.
    if (!parent.count(toId)) {
        result.path.reachable = false;
        result.success = true;
        return result;
    }

    // Reconstruct path backwards from toId.
    std::vector<std::string> hops;
    double latencyMs = 0.0;
    std::string cur = toId;

    while (true) {
        hops.push_back(cur);
        if (cur == fromId) break;
        if (edgeType.count(cur)) {
            latencyMs += estimateLatencyMs(edgeType[cur]);
        }
        cur = parent[cur];
    }
    std::reverse(hops.begin(), hops.end());

    result.path.hops               = std::move(hops);
    result.path.reachable          = true;
    result.path.estimatedLatencyMs = latencyMs;
    result.success = true;
    return result;
}

// ─── Private helpers ──────────────────────────────────────────────────────────

bool NetworkEngine::isValidIpv4(const std::string& ip) const noexcept {
    int parts = 0;
    int octet = 0;
    bool inNum = false;
    for (char c : ip) {
        if (c == '.') {
            if (!inNum || parts >= 3) return false;
            ++parts;
            octet = 0;
            inNum = false;
        } else if (c >= '0' && c <= '9') {
            octet = octet * 10 + (c - '0');
            if (octet > 255) return false;
            inNum = true;
        } else {
            return false;
        }
    }
    return inNum && parts == 3;
}

bool NetworkEngine::isValidCidr(const std::string& cidr) const noexcept {
    const auto slash = cidr.find('/');
    if (slash == std::string::npos) return false;
    const std::string ipPart     = cidr.substr(0, slash);
    const std::string prefixPart = cidr.substr(slash + 1);
    if (prefixPart.empty() || !isValidIpv4(ipPart)) return false;
    for (char c : prefixPart) {
        if (c < '0' || c > '9') return false;
    }
    int prefix = 0;
    try { prefix = std::stoi(prefixPart); } catch (...) { return false; }
    return prefix >= 0 && prefix <= 32;
}

bool NetworkEngine::isIpInSubnet(const std::string& ip,
                                   const std::string& cidr) const noexcept {
    if (!isValidIpv4(ip) || !isValidCidr(cidr)) return false;
    const auto slash       = cidr.find('/');
    const std::string netIp = cidr.substr(0, slash);
    int prefix = 0;
    try { prefix = std::stoi(cidr.substr(slash + 1)); } catch (...) { return false; }

    const uint32_t ipVal  = parseIpv4(ip);
    const uint32_t netVal = parseIpv4(netIp);
    // Shift of 32 is undefined behavior; handle /0 explicitly.
    const uint32_t mask   = (prefix == 0) ? 0u : (~0u << (32 - prefix));
    return (ipVal & mask) == (netVal & mask);
}

NetworkInterfaceType NetworkEngine::effectiveIfType(const NetworkInterface& iface) const noexcept {
    if (iface.type != NetworkInterfaceType::Unknown) return iface.type;
    for (const auto& net : networks_) {
        if (net.networkId == iface.networkId) return net.type;
    }
    return NetworkInterfaceType::Unknown;
}

double NetworkEngine::estimateLatencyMs(NetworkInterfaceType t) const noexcept {
    switch (t) {
        case NetworkInterfaceType::Ethernet: return  1.0;
        case NetworkInterfaceType::WiFi:     return 10.0;
        case NetworkInterfaceType::UART:     return 20.0;
        case NetworkInterfaceType::BLE:      return 15.0;
        case NetworkInterfaceType::CAN:      return  5.0;
        default:                             return 10.0;
    }
}

} // namespace nexussim::network
