#pragma once

#include <nexussim/core/EngineStatus.hpp>
#include <nexussim/plugin/PluginTypes.hpp>

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace nexussim::plugin {

// Authoritative PluginEngine for NexusSim.
//
// Manages plugin manifests, enabled/disabled state, plugin-provided component
// definitions, version compatibility, and local plugin discovery.
//
// MVP scope — no arbitrary code execution is performed.  Plugins contribute
// only data (component JSON files) that other engines consume.  Marketplace
// downloads and UI are out of scope for this layer.
//
// Architecture position:
//   ProjectEngine → PluginEngine
//   PluginEngine → workspace/plugins/enabled-plugins.json
//   PluginEngine → ComponentRegistryEngine (via collectComponentContributions)
//   PluginEngine → DiagnosticsEngine
//
// Usage:
//   1. loadProject()                   — load enabled-plugins.json; auto-discover manifests.
//   2. discoverPlugins(dir)            — scan an external directory for additional plugins.
//   3. validateEnabledPlugins()        — run all validation rules.
//   4. collectComponentContributions() — collect safe absolute paths to component files.
//   5. save()                          — persist enabled-plugins.json.
//   6. enablePlugin() / disablePlugin() — toggle plugin state.
class PluginEngine {
public:
    PluginEngine() = default;

    std::string        name()   const;
    core::EngineStatus status() const;

    // Load <projectRoot>/plugins/enabled-plugins.json.
    // A missing file is not an error; it results in an empty plugin list.
    // Also tries to auto-discover manifests from the localPaths listed in the file.
    PluginLoadResult loadProject(const std::filesystem::path& projectRoot);

    // Scan pluginDirectory for subdirectories containing nexus-plugin.json.
    // Newly discovered manifests are merged into the internal store.
    PluginDiscoveryResult discoverPlugins(const std::filesystem::path& pluginDirectory);

    // Set a plugin's enabled state to true.
    // If the plugin is not yet in the enabled list, it must be in discoveredPlugins.
    PluginMutationResult enablePlugin(const std::string& pluginId);

    // Set a plugin's enabled state to false.
    PluginMutationResult disablePlugin(const std::string& pluginId);

    // Validate all enabled plugins:
    //   - manifest present and valid
    //   - version is valid semver
    //   - NexusSim version is within compatibility range
    //   - contribution paths are safe (no traversal)
    //   - contribution files exist
    //   - no duplicate plugin IDs in the enabled list
    PluginValidationResult validateEnabledPlugins() const;

    // Collect absolute component file paths from all enabled plugins.
    // Disabled plugins contribute nothing.  Path safety is checked for every entry.
    PluginContributionResult collectComponentContributions() const;

    // Persist <projectRoot>/plugins/enabled-plugins.json.
    PluginSaveResult save() const;

    // Read-only accessors.
    std::vector<PluginManifest> listDiscoveredPlugins() const;
    std::vector<EnabledPlugin>  listEnabledPlugins()   const;

private:
    std::filesystem::path       projectRoot_;
    std::vector<EnabledPlugin>  enabledPlugins_;
    std::vector<PluginManifest> discoveredPlugins_;

    // ── Private helpers ───────────────────────────────────────────────────────

    // Read nexus-plugin.json from pluginDir.  Returns nullopt (with a diagnostic)
    // on JSON error or missing required fields.  Missing manifest file = nullopt + no diag.
    std::optional<PluginManifest> readManifest(const std::filesystem::path& pluginDir,
                                                std::vector<PluginDiagnostic>& diags) const;

    // Return true iff v is a valid "major.minor.patch" semver string.
    bool isSemVer(const std::string& v) const noexcept;

    // Return true iff current is >= minVer (if non-empty) and <= maxVer (if non-empty).
    bool isVersionCompatible(const std::string& current,
                              const std::string& minVer,
                              const std::string& maxVer) const noexcept;

    // Return true iff resolvedPath is strictly inside pluginDir (blocks path traversal).
    bool isPathSafe(const std::filesystem::path& pluginDir,
                    const std::filesystem::path& resolvedPath) const noexcept;

    // Return a pointer to the discovered manifest with the given pluginId, or nullptr.
    const PluginManifest* findDiscovered(const std::string& pluginId) const noexcept;
};

} // namespace nexussim::plugin
