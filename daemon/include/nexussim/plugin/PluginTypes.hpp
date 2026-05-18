#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace nexussim::plugin {

// ─── Manifest types ───────────────────────────────────────────────────────────

struct PluginCompatibility {
    std::string minVersion;    // inclusive lower bound, e.g. "0.1.0" (empty = no lower bound)
    std::string maxVersion;    // inclusive upper bound, e.g. "0.9.0" (empty = no upper bound)
};

struct PluginContributes {
    std::vector<std::string> components;  // relative paths to component JSON files
};

// Parsed content of a plugin's nexus-plugin.json.
struct PluginManifest {
    std::string schemaVersion;
    std::string pluginId;
    std::string displayName;
    std::string version;
    std::string publisher;
    PluginCompatibility compatibility;
    PluginContributes   contributes;
    std::filesystem::path pluginDir;  // absolute path to the directory containing nexus-plugin.json
};

// ─── Enabled plugin record ────────────────────────────────────────────────────

// One entry from workspace/plugins/enabled-plugins.json.
struct EnabledPlugin {
    std::string pluginId;
    bool enabled{true};
    std::string localPath;  // relative to projectRoot, or absolute
};

// ─── Contributions ────────────────────────────────────────────────────────────

struct PluginContribution {
    std::string pluginId;
    std::vector<std::filesystem::path> componentFiles;  // absolute, safety-checked paths
};

// ─── Diagnostics ─────────────────────────────────────────────────────────────

enum class PluginDiagnosticSeverity { Error, Warning, Info };

inline const char* pluginDiagSeverityToString(PluginDiagnosticSeverity s) noexcept {
    switch (s) {
        case PluginDiagnosticSeverity::Error:   return "error";
        case PluginDiagnosticSeverity::Warning: return "warning";
        case PluginDiagnosticSeverity::Info:    return "info";
    }
    return "info";
}

struct PluginDiagnostic {
    PluginDiagnosticSeverity severity{PluginDiagnosticSeverity::Info};
    std::string code;
    std::string message;
    std::optional<std::string> pluginId;
    std::string reason;
    std::string suggestedFix;
};

// ─── Result types ─────────────────────────────────────────────────────────────

struct PluginLoadResult {
    bool success{false};
    std::string errorCode;
    std::string errorMessage;
    std::vector<PluginDiagnostic> diagnostics;
};

struct PluginDiscoveryResult {
    bool success{false};
    std::string errorCode;
    std::string errorMessage;
    std::vector<PluginManifest>  discovered;   // manifests found in this discovery pass
    std::vector<PluginDiagnostic> diagnostics;
};

struct PluginMutationResult {
    bool success{false};
    std::string errorCode;
    std::string errorMessage;
};

struct PluginValidationResult {
    bool valid{false};
    std::vector<PluginDiagnostic> diagnostics;
};

struct PluginContributionResult {
    bool success{false};
    std::string errorCode;
    std::string errorMessage;
    std::vector<PluginContribution>  contributions;
    std::vector<PluginDiagnostic>    diagnostics;
};

struct PluginSaveResult {
    bool success{false};
    std::string errorCode;
    std::string errorMessage;
};

} // namespace nexussim::plugin
