#include <nexussim/plugin/PluginEngine.hpp>
#include <nexussim/version.hpp>

#include <nlohmann/json.hpp>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>
#include <unordered_set>

namespace nexussim::plugin {

namespace fs = std::filesystem;
using json   = nlohmann::json;

// ─── File-scope helpers ───────────────────────────────────────────────────────

namespace {

// Parse "major.minor.patch" into three ints.  Returns false on any parse error.
bool parseSemVer(const std::string& v, int& major, int& minor, int& patch) noexcept {
    std::istringstream ss(v);
    char d1, d2;
    if (!(ss >> major >> d1 >> minor >> d2 >> patch)) return false;
    if (d1 != '.' || d2 != '.') return false;
    if (major < 0 || minor < 0 || patch < 0) return false;
    // Reject extra trailing content (e.g. "1.2.3-rc1").
    char extra;
    return !(ss >> extra);
}

} // namespace

// ─── Public API ──────────────────────────────────────────────────────────────

std::string PluginEngine::name() const { return "PluginEngine"; }

core::EngineStatus PluginEngine::status() const {
    return {name(), core::EngineState::Ready, "0.1.0",
            "Plugin manifest and contribution engine"};
}

PluginLoadResult PluginEngine::loadProject(const fs::path& projectRoot) {
    projectRoot_ = projectRoot;
    enabledPlugins_.clear();
    discoveredPlugins_.clear();

    PluginLoadResult result;
    const auto configPath = projectRoot / "plugins" / "enabled-plugins.json";

    std::error_code ec;
    if (!fs::exists(configPath, ec)) {
        // A missing config is valid — the project simply has no plugins configured yet.
        result.success = true;
        return result;
    }

    std::ifstream f(configPath);
    if (!f.is_open()) {
        result.errorCode    = "plugin.config_open_failed";
        result.errorMessage = "Failed to open: " + configPath.string();
        return result;
    }

    json doc;
    try {
        doc = json::parse(f);
    } catch (const json::exception& e) {
        PluginDiagnostic d;
        d.severity     = PluginDiagnosticSeverity::Error;
        d.code         = "plugin.config_invalid_json";
        d.message      = "enabled-plugins.json contains invalid JSON — plugin list not loaded.";
        d.reason       = e.what();
        d.suggestedFix = "Fix the JSON syntax in plugins/enabled-plugins.json.";
        result.diagnostics.push_back(std::move(d));
        result.success = true;
        return result;
    }

    // ── Parse plugins array ───────────────────────────────────────────────────

    if (doc.contains("plugins") && doc["plugins"].is_array()) {
        for (const auto& p : doc["plugins"]) {
            EnabledPlugin ep;
            ep.pluginId  = p.value("pluginId", "");
            ep.enabled   = p.value("enabled", true);
            ep.localPath = p.value("localPath", "");
            if (!ep.pluginId.empty()) {
                enabledPlugins_.push_back(std::move(ep));
            }
        }
    }

    // ── Auto-discover manifests from each entry's localPath ───────────────────

    for (const auto& ep : enabledPlugins_) {
        if (ep.localPath.empty()) continue;

        fs::path pluginDir = ep.localPath;
        if (pluginDir.is_relative()) {
            pluginDir = projectRoot / pluginDir;
        }

        // Skip if we already have a manifest for this pluginId.
        if (findDiscovered(ep.pluginId)) continue;

        auto manifest = readManifest(pluginDir, result.diagnostics);
        if (manifest.has_value()) {
            discoveredPlugins_.push_back(std::move(*manifest));
        }
    }

    result.success = true;
    return result;
}

PluginDiscoveryResult PluginEngine::discoverPlugins(const fs::path& pluginDirectory) {
    PluginDiscoveryResult result;

    std::error_code ec;
    if (!fs::is_directory(pluginDirectory, ec)) {
        // Not a directory — not an error for MVP; return empty discovery result.
        result.success = true;
        return result;
    }

    for (const auto& entry : fs::directory_iterator(pluginDirectory, ec)) {
        if (!entry.is_directory()) continue;

        auto manifest = readManifest(entry.path(), result.diagnostics);
        if (!manifest.has_value()) continue;

        // Merge into internal store, skipping already-known plugin IDs.
        if (!findDiscovered(manifest->pluginId)) {
            discoveredPlugins_.push_back(*manifest);
        }
        result.discovered.push_back(std::move(*manifest));
    }

    result.success = true;
    return result;
}

PluginMutationResult PluginEngine::enablePlugin(const std::string& pluginId) {
    // Update existing entry if present.
    for (auto& ep : enabledPlugins_) {
        if (ep.pluginId == pluginId) {
            ep.enabled = true;
            return {true, {}, {}};
        }
    }
    // Add a new entry — requires a discovered manifest for the local path.
    const auto* manifest = findDiscovered(pluginId);
    if (!manifest) {
        return {false, "plugin.not_discovered",
                "Plugin '" + pluginId + "' has not been discovered. "
                "Call discoverPlugins() first."};
    }
    EnabledPlugin ep;
    ep.pluginId  = pluginId;
    ep.enabled   = true;
    ep.localPath = manifest->pluginDir.string();
    enabledPlugins_.push_back(std::move(ep));
    return {true, {}, {}};
}

PluginMutationResult PluginEngine::disablePlugin(const std::string& pluginId) {
    for (auto& ep : enabledPlugins_) {
        if (ep.pluginId == pluginId) {
            ep.enabled = false;
            return {true, {}, {}};
        }
    }
    return {false, "plugin.not_found",
            "Plugin '" + pluginId + "' is not in the enabled list."};
}

PluginValidationResult PluginEngine::validateEnabledPlugins() const {
    PluginValidationResult result;
    result.valid = true;

    auto addError = [&](const std::string& code, const std::string& msg,
                        const std::string& reason = {}, const std::string& fix = {},
                        std::optional<std::string> pid = std::nullopt) {
        PluginDiagnostic d;
        d.severity     = PluginDiagnosticSeverity::Error;
        d.code         = code;
        d.message      = msg;
        d.reason       = reason;
        d.suggestedFix = fix;
        d.pluginId     = pid;
        result.diagnostics.push_back(std::move(d));
        result.valid = false;
    };

    // ── Rule: Unique plugin IDs in enabled list ───────────────────────────────
    {
        std::unordered_set<std::string> seen;
        for (const auto& ep : enabledPlugins_) {
            if (seen.count(ep.pluginId)) {
                addError("plugin.duplicate_plugin_id",
                         "Duplicate plugin ID in enabled list: '" + ep.pluginId + "'.",
                         "Each plugin may appear at most once in enabled-plugins.json.",
                         "Remove the duplicate entry from plugins/enabled-plugins.json.",
                         ep.pluginId);
            }
            seen.insert(ep.pluginId);
        }
    }

    // ── Per-plugin validation (enabled only) ──────────────────────────────────
    for (const auto& ep : enabledPlugins_) {
        if (!ep.enabled) continue;

        // Rule: manifest must be known.
        const auto* manifest = findDiscovered(ep.pluginId);
        if (!manifest) {
            addError("plugin.manifest_not_found",
                     "Plugin '" + ep.pluginId + "' has no manifest — local path may not exist.",
                     "localPath: " + ep.localPath,
                     "Ensure the plugin directory exists and contains nexus-plugin.json.",
                     ep.pluginId);
            continue;
        }

        // Rule: plugin version must be valid semver.
        if (!isSemVer(manifest->version)) {
            addError("plugin.invalid_version",
                     "Plugin '" + ep.pluginId + "' has invalid version '" +
                         manifest->version + "'.",
                     "Plugin version must follow semantic versioning (major.minor.patch).",
                     "Set a valid semver string in the manifest, e.g. '1.0.0'.",
                     ep.pluginId);
        }

        // Rule: NexusSim version must be within compatibility range.
        if (!isVersionCompatible(nexussim::VERSION,
                                  manifest->compatibility.minVersion,
                                  manifest->compatibility.maxVersion)) {
            const std::string range =
                manifest->compatibility.minVersion + " – " +
                manifest->compatibility.maxVersion;
            addError("plugin.incompatible_version",
                     "Plugin '" + ep.pluginId + "' requires NexusSim " + range +
                         " but current version is " + nexussim::VERSION + ".",
                     "The NexusSim version is outside the plugin's declared compatibility range.",
                     "Update the plugin or use a compatible NexusSim version.",
                     ep.pluginId);
        }

        // Rule: contribution paths must be safe and files must exist.
        for (const auto& relPath : manifest->contributes.components) {
            const auto absPath = manifest->pluginDir / relPath;

            if (!isPathSafe(manifest->pluginDir, absPath)) {
                addError("plugin.path_traversal",
                         "Contribution path '" + relPath + "' in plugin '" + ep.pluginId +
                             "' escapes the plugin directory.",
                         "Path traversal detected — the resolved path is outside the plugin root.",
                         "Use only relative paths that stay inside the plugin directory.",
                         ep.pluginId);
                continue;
            }

            std::error_code pathEc;
            if (!fs::exists(absPath, pathEc)) {
                addError("plugin.contribution_not_found",
                         "Contribution file '" + relPath + "' does not exist in plugin '" +
                             ep.pluginId + "'.",
                         "Expected file: " + absPath.string(),
                         "Ensure the component file exists at the declared path.",
                         ep.pluginId);
            }
        }
    }

    return result;
}

PluginContributionResult PluginEngine::collectComponentContributions() const {
    PluginContributionResult result;
    result.success = true;

    for (const auto& ep : enabledPlugins_) {
        if (!ep.enabled) continue;

        const auto* manifest = findDiscovered(ep.pluginId);
        if (!manifest) {
            PluginDiagnostic d;
            d.severity     = PluginDiagnosticSeverity::Warning;
            d.code         = "plugin.manifest_not_found";
            d.message      = "No manifest for enabled plugin '" + ep.pluginId + "' — skipping contributions.";
            d.pluginId     = ep.pluginId;
            d.suggestedFix = "Ensure the plugin directory exists and contains nexus-plugin.json.";
            result.diagnostics.push_back(std::move(d));
            continue;
        }

        PluginContribution contrib;
        contrib.pluginId = ep.pluginId;

        for (const auto& relPath : manifest->contributes.components) {
            const auto absPath = manifest->pluginDir / relPath;

            if (!isPathSafe(manifest->pluginDir, absPath)) {
                PluginDiagnostic d;
                d.severity     = PluginDiagnosticSeverity::Error;
                d.code         = "plugin.path_traversal";
                d.message      = "Contribution '" + relPath + "' in '" + ep.pluginId +
                                  "' escapes plugin directory — skipped.";
                d.pluginId     = ep.pluginId;
                d.reason       = "Path traversal blocked for safety.";
                d.suggestedFix = "Use relative paths that stay inside the plugin directory.";
                result.diagnostics.push_back(std::move(d));
                continue;
            }

            std::error_code pathEc;
            if (!fs::exists(absPath, pathEc)) {
                PluginDiagnostic d;
                d.severity     = PluginDiagnosticSeverity::Warning;
                d.code         = "plugin.contribution_not_found";
                d.message      = "Contribution file '" + relPath + "' not found in '" +
                                  ep.pluginId + "' — skipped.";
                d.pluginId     = ep.pluginId;
                d.suggestedFix = "Ensure the file exists at: " + absPath.string();
                result.diagnostics.push_back(std::move(d));
                continue;
            }

            contrib.componentFiles.push_back(absPath);
        }

        result.contributions.push_back(std::move(contrib));
    }

    return result;
}

PluginSaveResult PluginEngine::save() const {
    PluginSaveResult result;

    if (projectRoot_.empty()) {
        result.errorCode    = "plugin.no_project";
        result.errorMessage = "No project loaded. Call loadProject() first.";
        return result;
    }

    const auto pluginsDir = projectRoot_ / "plugins";
    std::error_code ec;
    fs::create_directories(pluginsDir, ec);
    if (ec) {
        result.errorCode    = "plugin.mkdir_failed";
        result.errorMessage = "Cannot create plugins directory: " + ec.message();
        return result;
    }

    json doc;
    doc["schemaVersion"] = "1.0.0";

    json pluginsArr = json::array();
    for (const auto& ep : enabledPlugins_) {
        json obj;
        obj["pluginId"]  = ep.pluginId;
        obj["enabled"]   = ep.enabled;
        obj["localPath"] = ep.localPath;
        pluginsArr.push_back(std::move(obj));
    }
    doc["plugins"] = std::move(pluginsArr);

    const auto configPath = pluginsDir / "enabled-plugins.json";
    std::ofstream out(configPath);
    if (!out.is_open()) {
        result.errorCode    = "plugin.write_failed";
        result.errorMessage = "Cannot write: " + configPath.string();
        return result;
    }
    out << doc.dump(2) << "\n";

    result.success = true;
    return result;
}

std::vector<PluginManifest> PluginEngine::listDiscoveredPlugins() const {
    return discoveredPlugins_;
}

std::vector<EnabledPlugin> PluginEngine::listEnabledPlugins() const {
    return enabledPlugins_;
}

// ─── Private helpers ──────────────────────────────────────────────────────────

std::optional<PluginManifest> PluginEngine::readManifest(
    const fs::path& pluginDir,
    std::vector<PluginDiagnostic>& diags) const
{
    const auto manifestPath = pluginDir / "nexus-plugin.json";

    std::error_code ec;
    if (!fs::exists(manifestPath, ec)) {
        // Not a plugin directory — silent, not an error.
        return std::nullopt;
    }

    std::ifstream f(manifestPath);
    if (!f.is_open()) {
        PluginDiagnostic d;
        d.severity     = PluginDiagnosticSeverity::Error;
        d.code         = "plugin.manifest_open_failed";
        d.message      = "Cannot open manifest: " + manifestPath.string();
        d.suggestedFix = "Check file permissions.";
        diags.push_back(std::move(d));
        return std::nullopt;
    }

    json doc;
    try {
        doc = json::parse(f);
    } catch (const json::exception& e) {
        PluginDiagnostic d;
        d.severity     = PluginDiagnosticSeverity::Error;
        d.code         = "plugin.manifest_invalid_json";
        d.message      = "Manifest at '" + manifestPath.string() + "' contains invalid JSON.";
        d.reason       = e.what();
        d.suggestedFix = "Fix the JSON syntax in nexus-plugin.json.";
        diags.push_back(std::move(d));
        return std::nullopt;
    }

    // ── Validate required fields ───────────────────────────────────────────────

    const std::string pluginId = doc.value("pluginId", "");
    if (pluginId.empty()) {
        PluginDiagnostic d;
        d.severity     = PluginDiagnosticSeverity::Error;
        d.code         = "plugin.missing_field";
        d.message      = "Manifest at '" + manifestPath.string() +
                          "' is missing required field 'pluginId'.";
        d.suggestedFix = "Add a unique 'pluginId' to the manifest.";
        diags.push_back(std::move(d));
        return std::nullopt;
    }

    const std::string version = doc.value("version", "");
    if (version.empty()) {
        PluginDiagnostic d;
        d.severity     = PluginDiagnosticSeverity::Error;
        d.code         = "plugin.missing_field";
        d.message      = "Manifest for plugin '" + pluginId + "' is missing required field 'version'.";
        d.pluginId     = pluginId;
        d.suggestedFix = "Add a semantic version string, e.g. '0.1.0', to the manifest.";
        diags.push_back(std::move(d));
        return std::nullopt;
    }

    // ── Build manifest ────────────────────────────────────────────────────────

    PluginManifest m;
    m.schemaVersion = doc.value("schemaVersion", "1.0.0");
    m.pluginId      = pluginId;
    m.displayName   = doc.value("displayName", pluginId);
    m.version       = version;
    m.publisher     = doc.value("publisher", "");
    m.pluginDir     = pluginDir;

    if (doc.contains("nexusSimCompatibility") &&
        doc["nexusSimCompatibility"].is_object()) {
        const auto& compat = doc["nexusSimCompatibility"];
        m.compatibility.minVersion = compat.value("minVersion", "");
        m.compatibility.maxVersion = compat.value("maxVersion", "");
    }

    if (doc.contains("contributes") && doc["contributes"].is_object()) {
        const auto& contrib = doc["contributes"];
        if (contrib.contains("components") && contrib["components"].is_array()) {
            for (const auto& c : contrib["components"]) {
                if (c.is_string()) {
                    m.contributes.components.push_back(c.get<std::string>());
                }
            }
        }
    }

    return m;
}

bool PluginEngine::isSemVer(const std::string& v) const noexcept {
    int maj, min, pat;
    return parseSemVer(v, maj, min, pat);
}

bool PluginEngine::isVersionCompatible(const std::string& current,
                                        const std::string& minVer,
                                        const std::string& maxVer) const noexcept {
    int curMaj, curMin, curPat;
    if (!parseSemVer(current, curMaj, curMin, curPat)) return false;

    if (!minVer.empty()) {
        int minMaj, minMin, minPat;
        if (!parseSemVer(minVer, minMaj, minMin, minPat)) return false;
        // current must be >= min
        if (curMaj < minMaj) return false;
        if (curMaj == minMaj && curMin < minMin) return false;
        if (curMaj == minMaj && curMin == minMin && curPat < minPat) return false;
    }

    if (!maxVer.empty()) {
        int maxMaj, maxMin, maxPat;
        if (!parseSemVer(maxVer, maxMaj, maxMin, maxPat)) return false;
        // current must be <= max
        if (curMaj > maxMaj) return false;
        if (curMaj == maxMaj && curMin > maxMin) return false;
        if (curMaj == maxMaj && curMin == maxMin && curPat > maxPat) return false;
    }

    return true;
}

bool PluginEngine::isPathSafe(const fs::path& pluginDir,
                               const fs::path& resolvedPath) const noexcept {
    std::error_code ec;
    // weakly_canonical resolves . and .. without requiring path existence.
    const auto canonPlugin   = fs::weakly_canonical(pluginDir,    ec);
    if (ec) return false;
    const auto canonResolved = fs::weakly_canonical(resolvedPath, ec);
    if (ec) return false;

    // Check that every component of canonPlugin matches the leading components
    // of canonResolved, AND that canonResolved has at least one more component
    // (i.e. it is strictly inside pluginDir, not equal to it).
    auto pluginIt   = canonPlugin.begin();
    auto resolvedIt = canonResolved.begin();

    while (pluginIt != canonPlugin.end()) {
        if (resolvedIt == canonResolved.end() || *pluginIt != *resolvedIt) {
            return false;
        }
        ++pluginIt;
        ++resolvedIt;
    }
    return resolvedIt != canonResolved.end();
}

const PluginManifest* PluginEngine::findDiscovered(const std::string& pluginId) const noexcept {
    for (const auto& m : discoveredPlugins_) {
        if (m.pluginId == pluginId) return &m;
    }
    return nullptr;
}

} // namespace nexussim::plugin
