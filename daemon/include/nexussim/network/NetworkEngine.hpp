#pragma once

#include <nexussim/core/EngineStatus.hpp>
#include <nexussim/network/NetworkTypes.hpp>

#include <filesystem>
#include <string>
#include <vector>

namespace nexussim::network {

// Authoritative NetworkEngine for NexusSim.
//
// Models virtual IoT/robot network topology: devices, interfaces, IP
// addressing, routers, Wi-Fi access points, LAN segments, simulated latency,
// and connectivity diagnostics.  Does not implement OS-level packet forwarding
// and requires no elevated privileges.
//
// Architecture position:
//   ProjectEngine    ──► NetworkEngine ◄── ComponentRegistryEngine
//   ElectricalEngine ──► NetworkEngine
//   NetworkEngine ──► workspace/simulation/network.json
//   NetworkEngine ──► SimulationRuntime (topology data)
//   NetworkEngine ──► DiagnosticsEngine
//
// Usage:
//   1. loadProject()            — parse simulation/network.json; empty config is accepted.
//   2. addNetwork() / addNode() — mutate the in-memory topology.
//   3. validate()               — run all validation rules; returns diagnostics.
//   4. resolvePath()            — BFS connectivity check between two nodes.
//   5. save()                   — persist to simulation/network.json.
class NetworkEngine {
public:
    NetworkEngine() = default;

    std::string        name()   const;
    core::EngineStatus status() const;

    // Load <projectRoot>/simulation/network.json.
    // A missing file is not an error; it results in an empty topology.
    // Invalid JSON produces a diagnostic but does not fail the load.
    NetworkLoadResult loadProject(const std::filesystem::path& projectRoot);

    // Add a virtual network.  Returns an error if the network ID is already taken.
    NetworkMutationResult addNetwork(const VirtualNetwork& network);

    // Add a network node.  Returns an error if the instance ID is already taken.
    NetworkMutationResult addNode(const NetworkNode& node);

    // Run all network validation rules and return structured diagnostics.
    NetworkValidationResult validate() const;

    // Persist the current topology to <projectRoot>/simulation/network.json.
    NetworkSaveResult save() const;

    // Read-only accessors.
    std::vector<VirtualNetwork> listNetworks() const;
    std::vector<NetworkNode>    listNodes()    const;

    // BFS connectivity check between two node instance IDs.
    // Two nodes are adjacent when they share at least one networkId on their interfaces.
    // Latency is estimated by summing per-hop interface-type costs.
    NetworkPathResult resolvePath(const std::string& fromInstanceId,
                                  const std::string& toInstanceId) const;

private:
    std::filesystem::path       projectRoot_;
    std::vector<VirtualNetwork> networks_;
    std::vector<NetworkNode>    nodes_;

    // ── Private helpers ───────────────────────────────────────────────────────

    // Validate IPv4 notation: four octets 0–255 separated by '.'.
    bool isValidIpv4(const std::string& ip) const noexcept;

    // Validate CIDR notation: <valid-ipv4>/<prefix 0–32>.
    bool isValidCidr(const std::string& cidr) const noexcept;

    // Return true iff ip falls within the subnet defined by cidr.
    bool isIpInSubnet(const std::string& ip, const std::string& cidr) const noexcept;

    // Resolve effective interface type by falling back to parent network type when Unknown.
    NetworkInterfaceType effectiveIfType(const NetworkInterface& iface) const noexcept;

    // Simulated one-hop latency in milliseconds for the given interface type.
    double estimateLatencyMs(NetworkInterfaceType ifType) const noexcept;
};

} // namespace nexussim::network
