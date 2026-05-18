// PluginEngine tests.
//
// Covers: load/save, plugin discovery, manifest validation, version
// compatibility, path traversal blocking, component contributions, and
// disabled-plugin isolation.  All I/O uses real temp directories.

#include <algorithm>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include <nexussim/plugin/PluginEngine.hpp>
#include <nexussim/plugin/PluginTypes.hpp>

namespace {

namespace fs = std::filesystem;
using namespace nexussim::plugin;

// ── Test infrastructure ───────────────────────────────────────────────────────

int gPassed = 0;
int gFailed = 0;

void pass(const std::string& name) {
    std::cout << "[PASS] " << name << "\n";
    ++gPassed;
}

void fail(const std::string& name, const std::string& why) {
    std::cerr << "[FAIL] " << name << ": " << why << "\n";
    ++gFailed;
}

#define EXPECT(expr) \
    do { \
        if (!(expr)) { \
            fail(testName, "EXPECT(" #expr ") failed at line " + std::to_string(__LINE__)); \
            return; \
        } \
    } while (false)

struct TempGuard {
    fs::path path;
    explicit TempGuard(const std::string& suffix) {
        path = fs::temp_directory_path() /
               ("nexussim_plugtest_" + suffix + "_" + std::to_string(std::rand()));
        fs::create_directories(path);
    }
    ~TempGuard() {
        std::error_code ec;
        fs::remove_all(path, ec);
    }
};

void writeFile(const fs::path& p, const std::string& content) {
    fs::create_directories(p.parent_path());
    std::ofstream f(p);
    f << content;
}

void makeMinimalProject(const fs::path& root) {
    fs::create_directories(root / "plugins");
    writeFile(root / "nexus.project.json", R"({
        "schemaVersion": "0.1.0",
        "project": {"id": "plugin-test", "name": "Plugin Test", "version": "0.1.0"}
    })");
}

// Write a valid nexus-plugin.json to pluginDir.
void writeValidManifest(const fs::path& pluginDir,
                         const std::string& pluginId = "vendor.test-plugin",
                         const std::string& minVer   = "0.1.0",
                         const std::string& maxVer   = "0.9.0",
                         const std::vector<std::string>& components = {}) {
    fs::create_directories(pluginDir);
    std::string componentsJson = "[";
    for (std::size_t i = 0; i < components.size(); ++i) {
        componentsJson += "\"" + components[i] + "\"";
        if (i + 1 < components.size()) componentsJson += ",";
    }
    componentsJson += "]";

    writeFile(pluginDir / "nexus-plugin.json",
        R"({
            "schemaVersion": "1.0.0",
            "pluginId": ")" + pluginId + R"(",
            "displayName": "Test Plugin",
            "version": "0.1.0",
            "publisher": "TestVendor",
            "nexusSimCompatibility": {"minVersion": ")" + minVer +
                R"(", "maxVersion": ")" + maxVer + R"("},
            "contributes": {"components": )" + componentsJson + R"(}
        })");
}

// Write enabled-plugins.json for the project.
void writeEnabledPlugins(const fs::path& projectRoot,
                          const std::string& jsonBody) {
    writeFile(projectRoot / "plugins" / "enabled-plugins.json", jsonBody);
}

bool hasDiagCode(const std::vector<PluginDiagnostic>& diags, const std::string& code) {
    return std::any_of(diags.begin(), diags.end(),
                       [&](const PluginDiagnostic& d) { return d.code == code; });
}

// ── Test 1: Load empty enabled plugins file ───────────────────────────────────

void testLoadEmptyPluginsFile() {
    const std::string testName = "Load empty enabled plugins file";
    TempGuard tmp("t01_empty");
    makeMinimalProject(tmp.path);
    // No enabled-plugins.json exists.

    PluginEngine engine;
    const auto lr = engine.loadProject(tmp.path);

    EXPECT(lr.success);
    EXPECT(lr.diagnostics.empty());
    EXPECT(engine.listEnabledPlugins().empty());
    EXPECT(engine.listDiscoveredPlugins().empty());
    pass(testName);
}

// ── Test 2: Discover valid plugin manifest ────────────────────────────────────

void testDiscoverValidManifest() {
    const std::string testName = "Discover valid plugin manifest";
    TempGuard tmp("t02_discover");

    const fs::path pluginDir = tmp.path / "my-plugin";
    writeValidManifest(pluginDir, "vendor.my-plugin");

    PluginEngine engine;
    const auto dr = engine.discoverPlugins(tmp.path);

    EXPECT(dr.success);
    EXPECT(dr.diagnostics.empty());
    EXPECT(dr.discovered.size() == 1);
    EXPECT(dr.discovered[0].pluginId == "vendor.my-plugin");
    EXPECT(dr.discovered[0].version == "0.1.0");
    EXPECT(engine.listDiscoveredPlugins().size() == 1);
    pass(testName);
}

// ── Test 3: Detect invalid manifest JSON ─────────────────────────────────────

void testDetectInvalidManifestJson() {
    const std::string testName = "Detect invalid manifest JSON";
    TempGuard tmp("t03_bad_json");

    const fs::path pluginDir = tmp.path / "bad-plugin";
    fs::create_directories(pluginDir);
    writeFile(pluginDir / "nexus-plugin.json", "{ this is not valid json ]");

    PluginEngine engine;
    const auto dr = engine.discoverPlugins(tmp.path);

    EXPECT(dr.success);
    EXPECT(hasDiagCode(dr.diagnostics, "plugin.manifest_invalid_json"));
    EXPECT(dr.discovered.empty());
    pass(testName);
}

// ── Test 4: Detect missing required field ─────────────────────────────────────

void testDetectMissingRequiredField() {
    const std::string testName = "Detect missing required field";
    TempGuard tmp("t04_missing_field");

    // Manifest without pluginId.
    const fs::path pluginDir = tmp.path / "no-id-plugin";
    fs::create_directories(pluginDir);
    writeFile(pluginDir / "nexus-plugin.json", R"({
        "schemaVersion": "1.0.0",
        "displayName": "No ID Plugin",
        "version": "0.1.0"
    })");

    PluginEngine engine;
    const auto dr = engine.discoverPlugins(tmp.path);

    EXPECT(dr.success);
    EXPECT(hasDiagCode(dr.diagnostics, "plugin.missing_field"));
    EXPECT(dr.discovered.empty());
    pass(testName);
}

// ── Test 5: Detect duplicate plugin ID ───────────────────────────────────────

void testDetectDuplicatePluginId() {
    const std::string testName = "Detect duplicate plugin ID";
    TempGuard tmp("t05_dup_id");
    makeMinimalProject(tmp.path);

    // Two entries with the same pluginId in enabled-plugins.json.
    writeEnabledPlugins(tmp.path, R"({
        "schemaVersion": "1.0.0",
        "plugins": [
            {"pluginId": "vendor.same-id", "enabled": true,  "localPath": "plugins/p1"},
            {"pluginId": "vendor.same-id", "enabled": false, "localPath": "plugins/p2"}
        ]
    })");

    PluginEngine engine;
    engine.loadProject(tmp.path);

    const auto vr = engine.validateEnabledPlugins();
    EXPECT(hasDiagCode(vr.diagnostics, "plugin.duplicate_plugin_id"));
    pass(testName);
}

// ── Test 6: Detect incompatible NexusSim version ─────────────────────────────

void testDetectIncompatibleVersion() {
    const std::string testName = "Detect incompatible NexusSim version";
    TempGuard tmp("t06_incompat");
    makeMinimalProject(tmp.path);

    // Plugin requires max 0.0.9 but NexusSim is 0.1.0 → incompatible.
    const fs::path pluginDir = tmp.path / "plugins" / "old-plugin";
    writeValidManifest(pluginDir, "vendor.old-plugin", "0.0.1", "0.0.9");

    writeEnabledPlugins(tmp.path, R"({
        "schemaVersion": "1.0.0",
        "plugins": [
            {"pluginId": "vendor.old-plugin", "enabled": true, "localPath": "plugins/old-plugin"}
        ]
    })");

    PluginEngine engine;
    engine.loadProject(tmp.path);  // auto-discovers manifest from localPath

    const auto vr = engine.validateEnabledPlugins();
    EXPECT(hasDiagCode(vr.diagnostics, "plugin.incompatible_version"));
    pass(testName);
}

// ── Test 7: Reject path traversal contribution ───────────────────────────────

void testRejectPathTraversal() {
    const std::string testName = "Reject path traversal contribution";
    TempGuard tmp("t07_traversal");
    makeMinimalProject(tmp.path);

    // Plugin manifest declares a contribution path that escapes the plugin dir.
    const fs::path pluginDir = tmp.path / "plugins" / "evil-plugin";
    writeValidManifest(pluginDir, "vendor.evil-plugin", "0.1.0", "0.9.0",
                        {"../../escape.json"});

    writeEnabledPlugins(tmp.path, R"({
        "schemaVersion": "1.0.0",
        "plugins": [
            {"pluginId": "vendor.evil-plugin", "enabled": true, "localPath": "plugins/evil-plugin"}
        ]
    })");

    PluginEngine engine;
    engine.loadProject(tmp.path);

    // validateEnabledPlugins must catch path traversal.
    const auto vr = engine.validateEnabledPlugins();
    EXPECT(hasDiagCode(vr.diagnostics, "plugin.path_traversal"));

    // collectComponentContributions must also block it.
    const auto cr = engine.collectComponentContributions();
    EXPECT(hasDiagCode(cr.diagnostics, "plugin.path_traversal"));
    // No component files should be returned for the traversal path.
    bool anyContrib = false;
    for (const auto& c : cr.contributions) {
        if (!c.componentFiles.empty()) anyContrib = true;
    }
    EXPECT(!anyContrib);
    pass(testName);
}

// ── Test 8: Collect component contribution from enabled plugin ────────────────

void testCollectComponentContribution() {
    const std::string testName = "Collect component contribution from enabled plugin";
    TempGuard tmp("t08_contribution");
    makeMinimalProject(tmp.path);

    const fs::path pluginDir = tmp.path / "plugins" / "good-plugin";
    // Create the component file the manifest declares.
    writeFile(pluginDir / "components" / "my-sensor.json",
              R"({"id": "vendor.my-sensor", "name": "My Sensor"})");
    writeValidManifest(pluginDir, "vendor.good-plugin", "0.1.0", "0.9.0",
                        {"components/my-sensor.json"});

    writeEnabledPlugins(tmp.path, R"({
        "schemaVersion": "1.0.0",
        "plugins": [
            {"pluginId": "vendor.good-plugin", "enabled": true, "localPath": "plugins/good-plugin"}
        ]
    })");

    PluginEngine engine;
    const auto lr = engine.loadProject(tmp.path);
    EXPECT(lr.success);

    // Validate first — should pass.
    const auto vr = engine.validateEnabledPlugins();
    EXPECT(vr.valid);

    // Collect contributions.
    const auto cr = engine.collectComponentContributions();
    EXPECT(cr.success);
    EXPECT(cr.contributions.size() == 1);
    EXPECT(cr.contributions[0].pluginId == "vendor.good-plugin");
    EXPECT(cr.contributions[0].componentFiles.size() == 1);
    EXPECT(cr.diagnostics.empty());
    pass(testName);
}

// ── Test 9: Disabled plugin contributes nothing ───────────────────────────────

void testDisabledPluginContributesNothing() {
    const std::string testName = "Disabled plugin contributes nothing";
    TempGuard tmp("t09_disabled");
    makeMinimalProject(tmp.path);

    const fs::path pluginDir = tmp.path / "plugins" / "disabled-plugin";
    writeFile(pluginDir / "components" / "comp.json",
              R"({"id": "vendor.comp"})");
    writeValidManifest(pluginDir, "vendor.disabled-plugin", "0.1.0", "0.9.0",
                        {"components/comp.json"});

    // Plugin is listed but enabled = false.
    writeEnabledPlugins(tmp.path, R"({
        "schemaVersion": "1.0.0",
        "plugins": [
            {"pluginId": "vendor.disabled-plugin", "enabled": false, "localPath": "plugins/disabled-plugin"}
        ]
    })");

    PluginEngine engine;
    engine.loadProject(tmp.path);

    const auto cr = engine.collectComponentContributions();
    EXPECT(cr.success);
    EXPECT(cr.contributions.empty());
    EXPECT(cr.diagnostics.empty());
    pass(testName);
}

// ── Test 10: Missing plugin path produces diagnostic ─────────────────────────

void testMissingPluginPath() {
    const std::string testName = "Missing plugin path produces diagnostic";
    TempGuard tmp("t10_missing_path");
    makeMinimalProject(tmp.path);

    // localPath points to a directory that does not exist.
    writeEnabledPlugins(tmp.path, R"({
        "schemaVersion": "1.0.0",
        "plugins": [
            {"pluginId": "vendor.ghost-plugin", "enabled": true, "localPath": "plugins/does-not-exist"}
        ]
    })");

    PluginEngine engine;
    const auto lr = engine.loadProject(tmp.path);
    EXPECT(lr.success);  // load should succeed (missing path is not fatal at load time)

    const auto vr = engine.validateEnabledPlugins();
    EXPECT(hasDiagCode(vr.diagnostics, "plugin.manifest_not_found"));
    pass(testName);
}

} // namespace

int main() {
    std::srand(42);

    testLoadEmptyPluginsFile();
    testDiscoverValidManifest();
    testDetectInvalidManifestJson();
    testDetectMissingRequiredField();
    testDetectDuplicatePluginId();
    testDetectIncompatibleVersion();
    testRejectPathTraversal();
    testCollectComponentContribution();
    testDisabledPluginContributesNothing();
    testMissingPluginPath();

    std::cout << "\nResults: " << gPassed << " passed, " << gFailed << " failed.\n";
    return gFailed > 0 ? 1 : 0;
}
