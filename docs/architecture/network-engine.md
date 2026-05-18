# NetworkEngine Architecture

The `NetworkEngine` models virtual IoT/robot network topology inside a NexusSim project. It covers devices, interfaces, IP addressing, routers, Wi-Fi access points, LAN segments, simulated latency, and connectivity diagnostics.

**No OS-level packet forwarding is implemented. No elevated privileges are required.**

---

## Architecture Diagram

```mermaid
flowchart TD
    PROJECT[ProjectEngine]
    REGISTRY[ComponentRegistryEngine]
    ELECTRICAL[ElectricalEngine]
    NETWORK[NetworkEngine]
    RUNTIME[SimulationRuntime]
    DIAGNOSTICS[DiagnosticsEngine]
    FILE[workspace/simulation/network.json]

    PROJECT --> NETWORK
    REGISTRY --> NETWORK
    ELECTRICAL --> NETWORK
    NETWORK --> FILE
    NETWORK --> RUNTIME
    NETWORK --> DIAGNOSTICS
```

---

## Location

| File | Role |
|---|---|
| `daemon/include/nexussim/network/NetworkTypes.hpp` | All enums, structs, and result types |
| `daemon/include/nexussim/network/NetworkEngine.hpp` | Engine class declaration |
| `daemon/src/network/NetworkEngine.cpp` | Full implementation |
| `daemon/tests/network_engine_tests.cpp` | 12 unit tests |

---

## Data Model

### VirtualNetwork

Represents a logical IP network segment.

```json
{
  "networkId": "robot-lan",
  "type": "wifi",
  "cidr": "192.168.10.0/24",
  "gateway": "192.168.10.1"
}
```

Supported types: `wifi`, `ethernet`, `uart`, `ble`, `can`.

### NetworkNode

Represents a device participating in the network.

```json
{
  "instanceId": "mcu-1",
  "role": "client",
  "interfaces": [
    {
      "name": "wlan0",
      "networkId": "robot-lan",
      "ip": "192.168.10.2"
    }
  ]
}
```

Supported roles: `router`, `access_point`, `client`, `bridge`.

### network.json

Stored at `<projectRoot>/simulation/network.json`. A missing file is valid — the engine starts with an empty topology.

---

## API

```cpp
class NetworkEngine {
public:
    // Load simulation/network.json. Missing file is not an error.
    NetworkLoadResult loadProject(const std::filesystem::path& projectRoot);

    // Add a virtual network. Errors on duplicate network ID.
    NetworkMutationResult addNetwork(const VirtualNetwork& network);

    // Add a network node. Errors on duplicate instance ID.
    NetworkMutationResult addNode(const NetworkNode& node);

    // Run all validation rules.
    NetworkValidationResult validate() const;

    // Persist to simulation/network.json.
    NetworkSaveResult save() const;

    // Read-only accessors.
    std::vector<VirtualNetwork> listNetworks() const;
    std::vector<NetworkNode>    listNodes()    const;

    // BFS connectivity check + latency estimate.
    NetworkPathResult resolvePath(const std::string& fromInstanceId,
                                  const std::string& toInstanceId) const;
};
```

---

## Validation Rules

| Code | Severity | Description |
|---|---|---|
| `network.duplicate_network_id` | Error | Two networks share the same ID |
| `network.duplicate_instance_id` | Error | Two nodes share the same instance ID |
| `network.unknown_network_ref` | Error | Interface references a network ID not in the networks list |
| `network.invalid_ip` | Error | Interface IP is not valid IPv4 |
| `network.invalid_cidr` | Error | Network CIDR is malformed |
| `network.invalid_gateway_ip` | Error | Gateway is not valid IPv4 |
| `network.duplicate_ip` | Error | Two nodes share the same IP on the same network |
| `network.gateway_not_in_subnet` | Error | Gateway IP falls outside the network's CIDR |
| `network.wifi_client_no_ap` | Warning | Wi-Fi client has no router or AP on the same network |
| `network.router_no_interface` | Warning | Router/AP has no interfaces configured |
| `network.unreachable_node` | Warning | Node has no interfaces and cannot communicate |
| `network.ble_ip_node` | Warning | BLE-only device has an IP address assigned without a bridge |
| `network.invalid_json` | Error | network.json contains malformed JSON (topology not loaded) |

---

## Path Resolution

`resolvePath(fromId, toId)` runs a BFS over the network graph. Two nodes are **adjacent** when they share at least one `networkId` across their interfaces.

Latency is estimated by summing per-hop costs:

| Interface type | Estimated latency per hop |
|---|---|
| Ethernet | 1 ms |
| CAN | 5 ms |
| BLE | 15 ms |
| Wi-Fi | 10 ms |
| UART | 20 ms |

---

## CLI Commands

```bash
# Validate all network topology rules
nexussim-daemon validate-network "D:/Projects/TestRobot"

# Print all networks and nodes
nexussim-daemon network-topology "D:/Projects/TestRobot"

# Resolve path and estimate latency between two nodes
nexussim-daemon network-path "D:/Projects/TestRobot" mcu-1 router-1
```

---

## Test Coverage

12 tests in `daemon/tests/network_engine_tests.cpp`:

1. Load empty network config (no network.json)
2. Add Wi-Fi network; reject duplicate network ID
3. Add router node; reject duplicate instance ID
4. Add client node; validate clean topology with router
5. Detect duplicate IP on same network
6. Detect invalid IP address format
7. Detect invalid CIDR notation
8. Detect interface referencing unknown network
9. Detect Wi-Fi client with no AP or router
10. Resolve reachable path (2-hop, Ethernet)
11. Detect node with no interfaces (unreachable)
12. Load file with invalid JSON without crashing

---

## Known MVP Limitations

- No multi-hop routing through intermediate router nodes (BFS treats all shared-network adjacencies as direct links).
- No DHCP simulation — all IPs must be explicitly assigned.
- No VLAN, subnet isolation, or firewall modeling.
- No IPv6 support.
- Latency estimates are fixed per interface type, not distance- or load-based.
