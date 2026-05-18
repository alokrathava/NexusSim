#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace nexussim::network {

// ─── Interface types ──────────────────────────────────────────────────────────

enum class NetworkInterfaceType {
    WiFi,
    Ethernet,
    UART,
    BLE,
    CAN,
    Unknown
};

inline NetworkInterfaceType networkInterfaceTypeFromString(const std::string& s) noexcept {
    if (s == "wifi")     return NetworkInterfaceType::WiFi;
    if (s == "ethernet") return NetworkInterfaceType::Ethernet;
    if (s == "uart")     return NetworkInterfaceType::UART;
    if (s == "ble")      return NetworkInterfaceType::BLE;
    if (s == "can")      return NetworkInterfaceType::CAN;
    return NetworkInterfaceType::Unknown;
}

inline const char* networkInterfaceTypeToString(NetworkInterfaceType t) noexcept {
    switch (t) {
        case NetworkInterfaceType::WiFi:     return "wifi";
        case NetworkInterfaceType::Ethernet: return "ethernet";
        case NetworkInterfaceType::UART:     return "uart";
        case NetworkInterfaceType::BLE:      return "ble";
        case NetworkInterfaceType::CAN:      return "can";
        case NetworkInterfaceType::Unknown:  return "unknown";
    }
    return "unknown";
}

// ─── Node roles ───────────────────────────────────────────────────────────────

enum class NetworkNodeRole {
    Router,
    AccessPoint,
    Client,
    Bridge,
    Unknown
};

inline NetworkNodeRole networkNodeRoleFromString(const std::string& s) noexcept {
    if (s == "router")       return NetworkNodeRole::Router;
    if (s == "access_point") return NetworkNodeRole::AccessPoint;
    if (s == "client")       return NetworkNodeRole::Client;
    if (s == "bridge")       return NetworkNodeRole::Bridge;
    return NetworkNodeRole::Unknown;
}

inline const char* networkNodeRoleToString(NetworkNodeRole r) noexcept {
    switch (r) {
        case NetworkNodeRole::Router:      return "router";
        case NetworkNodeRole::AccessPoint: return "access_point";
        case NetworkNodeRole::Client:      return "client";
        case NetworkNodeRole::Bridge:      return "bridge";
        case NetworkNodeRole::Unknown:     return "unknown";
    }
    return "unknown";
}

// ─── Network topology types ───────────────────────────────────────────────────

struct VirtualNetwork {
    std::string networkId;
    NetworkInterfaceType type{NetworkInterfaceType::Unknown};
    std::string cidr;       // e.g. "192.168.10.0/24"
    std::string gateway;    // e.g. "192.168.10.1"
};

struct NetworkInterface {
    std::string name;
    std::string networkId;
    std::string ip;
    // Optional per-interface type override; Unknown means inherit from network type.
    NetworkInterfaceType type{NetworkInterfaceType::Unknown};
};

struct NetworkNode {
    std::string instanceId;
    NetworkNodeRole role{NetworkNodeRole::Unknown};
    std::vector<NetworkInterface> interfaces;
};

// ─── Path resolution ──────────────────────────────────────────────────────────

struct NetworkPath {
    std::string fromInstanceId;
    std::string toInstanceId;
    std::vector<std::string> hops;        // instanceIds from source to destination
    bool reachable{false};
    double estimatedLatencyMs{0.0};
};

// ─── Diagnostics ──────────────────────────────────────────────────────────────

enum class NetworkDiagnosticSeverity { Error, Warning, Info };

inline const char* networkDiagSeverityToString(NetworkDiagnosticSeverity s) noexcept {
    switch (s) {
        case NetworkDiagnosticSeverity::Error:   return "error";
        case NetworkDiagnosticSeverity::Warning: return "warning";
        case NetworkDiagnosticSeverity::Info:    return "info";
    }
    return "info";
}

struct NetworkDiagnostic {
    NetworkDiagnosticSeverity severity{NetworkDiagnosticSeverity::Info};
    std::string code;
    std::string message;
    std::optional<std::string> instanceId;
    std::optional<std::string> networkId;
    std::string reason;
    std::string suggestedFix;
};

// ─── Result types ─────────────────────────────────────────────────────────────

struct NetworkLoadResult {
    bool success{false};
    std::string errorCode;
    std::string errorMessage;
    std::vector<NetworkDiagnostic> diagnostics;
};

struct NetworkMutationResult {
    bool success{false};
    std::string errorCode;
    std::string errorMessage;
};

struct NetworkValidationResult {
    bool valid{false};
    std::vector<NetworkDiagnostic> diagnostics;
};

struct NetworkSaveResult {
    bool success{false};
    std::string errorCode;
    std::string errorMessage;
};

struct NetworkPathResult {
    bool success{false};
    std::string errorCode;
    std::string errorMessage;
    NetworkPath path;
};

} // namespace nexussim::network
