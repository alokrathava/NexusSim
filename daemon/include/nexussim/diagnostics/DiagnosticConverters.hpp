#pragma once

#include <nexussim/diagnostics/Diagnostic.hpp>
#include <nexussim/electrical/ElectricalTypes.hpp>
#include <nexussim/firmware/FirmwareTypes.hpp>
#include <nexussim/network/NetworkTypes.hpp>
#include <nexussim/plugin/PluginTypes.hpp>
#include <nexussim/power/PowerTypes.hpp>

// Converts each engine's private diagnostic type to the canonical
// nexussim::diagnostics::Diagnostic used by DiagnosticsEngine.
//
// Each engine owns its own severity enum and struct so it can evolve
// independently. Conversion happens once at the aggregation boundary
// (validate-all / future HTTP handler), not inside the engines themselves.

namespace nexussim::diagnostics {

// ── Severity helpers ──────────────────────────────────────────────────────────

inline DiagnosticSeverity toSeverity(electrical::ElectricalDiagnosticSeverity s) noexcept {
    switch (s) {
        case electrical::ElectricalDiagnosticSeverity::Error:   return DiagnosticSeverity::Error;
        case electrical::ElectricalDiagnosticSeverity::Warning: return DiagnosticSeverity::Warning;
        case electrical::ElectricalDiagnosticSeverity::Info:    return DiagnosticSeverity::Info;
    }
    return DiagnosticSeverity::Info;
}

inline DiagnosticSeverity toSeverity(power::PowerDiagnosticSeverity s) noexcept {
    switch (s) {
        case power::PowerDiagnosticSeverity::Error:   return DiagnosticSeverity::Error;
        case power::PowerDiagnosticSeverity::Warning: return DiagnosticSeverity::Warning;
        case power::PowerDiagnosticSeverity::Info:    return DiagnosticSeverity::Info;
    }
    return DiagnosticSeverity::Info;
}

inline DiagnosticSeverity toSeverity(network::NetworkDiagnosticSeverity s) noexcept {
    switch (s) {
        case network::NetworkDiagnosticSeverity::Error:   return DiagnosticSeverity::Error;
        case network::NetworkDiagnosticSeverity::Warning: return DiagnosticSeverity::Warning;
        case network::NetworkDiagnosticSeverity::Info:    return DiagnosticSeverity::Info;
    }
    return DiagnosticSeverity::Info;
}

inline DiagnosticSeverity toSeverity(firmware::FirmwareDiagnosticSeverity s) noexcept {
    switch (s) {
        case firmware::FirmwareDiagnosticSeverity::Error:   return DiagnosticSeverity::Error;
        case firmware::FirmwareDiagnosticSeverity::Warning: return DiagnosticSeverity::Warning;
        case firmware::FirmwareDiagnosticSeverity::Info:    return DiagnosticSeverity::Info;
    }
    return DiagnosticSeverity::Info;
}

inline DiagnosticSeverity toSeverity(plugin::PluginDiagnosticSeverity s) noexcept {
    switch (s) {
        case plugin::PluginDiagnosticSeverity::Error:   return DiagnosticSeverity::Error;
        case plugin::PluginDiagnosticSeverity::Warning: return DiagnosticSeverity::Warning;
        case plugin::PluginDiagnosticSeverity::Info:    return DiagnosticSeverity::Info;
    }
    return DiagnosticSeverity::Info;
}

// ── Per-engine converters ─────────────────────────────────────────────────────

inline Diagnostic toCanonical(const electrical::ElectricalDiagnostic& d) {
    Diagnostic out;
    out.severity     = toSeverity(d.severity);
    out.category     = DiagnosticCategory::Wiring;
    out.message      = d.message;
    out.ruleId       = d.code;
    out.sourceEngine = "ElectricalEngine";
    if (d.instanceId) out.affectedNodes.push_back(*d.instanceId);
    if (d.netId)      out.affectedConnections.push_back(*d.netId);
    return out;
}

inline Diagnostic toCanonical(const power::PowerDiagnostic& d) {
    Diagnostic out;
    out.severity      = toSeverity(d.severity);
    out.category      = DiagnosticCategory::Power;
    out.message       = d.message;
    out.reason        = d.reason;
    out.suggestedFix  = d.suggestedFix;
    out.affectedNodes = d.affectedNodes;
    out.ruleId        = d.ruleId;
    out.sourceEngine  = "PowerEngine";
    return out;
}

inline Diagnostic toCanonical(const network::NetworkDiagnostic& d) {
    Diagnostic out;
    out.severity     = toSeverity(d.severity);
    out.category     = DiagnosticCategory::Network;
    out.message      = d.message;
    out.reason       = d.reason;
    out.suggestedFix = d.suggestedFix;
    out.ruleId       = d.code;
    out.sourceEngine = "NetworkEngine";
    if (d.instanceId) out.affectedNodes.push_back(*d.instanceId);
    if (d.networkId)  out.affectedNodes.push_back(*d.networkId);
    return out;
}

inline Diagnostic toCanonical(const firmware::FirmwareDiagnostic& d) {
    Diagnostic out;
    out.severity     = toSeverity(d.severity);
    out.category     = DiagnosticCategory::FirmwareBinding;
    out.message      = d.message;
    out.reason       = d.reason;
    out.suggestedFix = d.suggestedFix;
    out.ruleId       = d.code;
    out.sourceEngine = "FirmwareEngine";
    if (!d.targetId.empty()) out.affectedNodes.push_back(d.targetId);
    return out;
}

inline Diagnostic toCanonical(const plugin::PluginDiagnostic& d) {
    Diagnostic out;
    out.severity     = toSeverity(d.severity);
    out.category     = DiagnosticCategory::ComponentRegistry;
    out.message      = d.message;
    out.reason       = d.reason;
    out.suggestedFix = d.suggestedFix;
    out.ruleId       = d.code;
    out.sourceEngine = "PluginEngine";
    if (d.pluginId) out.affectedNodes.push_back(*d.pluginId);
    return out;
}

// PhysicalLayoutEngine::validate() already returns vector<Diagnostic> directly —
// no converter needed.

} // namespace nexussim::diagnostics
