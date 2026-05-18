# PluginEngine Architecture

The `PluginEngine` manages plugin manifests, enabled/disabled state, NexusSim version compatibility, local plugin discovery, and safe component file contributions for the NexusSim project.

**MVP scope — no arbitrary plugin code is executed.  Plugins contribute only data (component JSON files).  Marketplace downloads and UI are out of scope.**

---

## Architecture Diagram

```mermaid
flowchart TD
    PROJECT[ProjectEngine]
    PLUGINS[PluginEngine]
    REGISTRY[ComponentRegistryEngine]
    DIAGNOSTICS[DiagnosticsEngine]
    ENABLED[workspace/plugins/enabled-plugins.json]
    LOCAL[Local Plugin Directory]
    COMPONENTS[Plugin Component Contributions]

    PROJECT --> PLUGINS
    ENABLED --> PLUGINS
    LOCAL --> PLUGINS
    PLUGINS --> COMPONENTS
    COMPONENTS --> REGISTRY
    PLUGINS --> DIAGNOSTICS
```

---

## Location

| File | Role |
|---|---|
| `daemon/include/nexussim/plugin/PluginTypes.hpp` | All enums, structs, and result types |
| `daemon/include/nexussim/plugin/PluginEngine.hpp` | Engine class declaration |
| `daemon/src/plugin/PluginEngine.cpp` | Full implementation |
| `daemon/tests/plugin_engine_tests.cpp` | 10 unit tests |

---

## Data Model

### nexus-plugin.json (plugin manifest)

Each plugin directory must contain a `nexus-plugin.json` file at its root.

```json
{
  "schemaVersion": "1.0.0",
  "pluginId": "vendor.esp32.extra-components",
  "displayName": "ESP32 Extra Components",
  "version": "0.1.0",
  "publisher": "Vendor",
  "nexusSimCompatibility": {
    "minVersion": "0.1.0",
    "maxVersion": "0.9.0"
  },
  "contributes": {
    "components": [
      "components/esp32-s3-devkit.json"
    ]
  }
}
```

- `nexusSimCompatibility` bounds are inclusive.  Either bound may be omitted (no restriction).
- `contributes.components` paths are relative to the plugin directory root.

### enabled-plugins.json

Stored at `<projectRoot>/plugins/enabled-plugins.json`.

```json
{
  "schemaVersion": "1.0.0",
  "plugins": [
    {
      "pluginId": "vendor.esp32.extra-components",
      "enabled": true,
      "localPath": "plugins/vendor.esp32.extra-components"
    }
  ]
}
```

`localPath` is relative to the project root.  Absolute paths are also accepted.

---

## API

```cpp
class PluginEngine {
public:
    // Load plugins/enabled-plugins.json. Missing file is not an error.
    // Auto-discovers manifests from each plugin's localPath.
    PluginLoadResult loadProject(const std::filesystem::path& projectRoot);

    // Scan a directory for subdirectories containing nexus-plugin.json.
    PluginDiscoveryResult discoverPlugins(const std::filesystem::path& pluginDirectory);

    // Toggle enabled state. enablePlugin requires the plugin to be discovered.
    PluginMutationResult enablePlugin(const std::string& pluginId);
    PluginMutationResult disablePlugin(const std::string& pluginId);

    // Validate all enabled plugins (manifest, version, compat, path safety, file existence).
    PluginValidationResult validateEnabledPlugins() const;

    // Collect absolute, safety-checked component file paths from enabled plugins.
    // Disabled plugins contribute nothing.
    PluginContributionResult collectComponentContributions() const;

    // Persist plugins/enabled-plugins.json.
    PluginSaveResult save() const;

    // Read-only accessors.
    std::vector<PluginManifest> listDiscoveredPlugins() const;
    std::vector<EnabledPlugin>  listEnabledPlugins()   const;
};
```

---

## Validation Rules

| Code | Severity | Description |
|---|---|---|
| `plugin.duplicate_plugin_id` | Error | Two entries in enabled-plugins.json share the same pluginId |
| `plugin.manifest_not_found` | Error | Enabled plugin has no discoverable nexus-plugin.json |
| `plugin.manifest_invalid_json` | Error | nexus-plugin.json contains malformed JSON |
| `plugin.missing_field` | Error | Required field (pluginId or version) is absent from manifest |
| `plugin.invalid_version` | Error | Plugin version is not valid semantic versioning |
| `plugin.incompatible_version` | Error | NexusSim version is outside the plugin's declared range |
| `plugin.path_traversal` | Error | A contribution path escapes the plugin directory |
| `plugin.contribution_not_found` | Error | A declared component file does not exist |
| `plugin.config_invalid_json` | Error | enabled-plugins.json contains malformed JSON |

---

## Path Safety

`collectComponentContributions()` and `validateEnabledPlugins()` both apply path traversal checks:

1. Resolve the contribution path: `pluginDir / relPath`
2. Apply `std::filesystem::weakly_canonical()` to both `pluginDir` and the resolved path
3. Verify the resolved path is strictly **inside** `pluginDir` (more path components, all matching the prefix)

Contributions that fail this check are skipped with a `plugin.path_traversal` diagnostic.

---

## Version Compatibility

The engine compares NexusSim `VERSION` (from `version.hpp`) against the plugin's declared range using integer semver comparison:

- `minVersion`: current must be ≥ min
- `maxVersion`: current must be ≤ max
- Either bound may be absent (no restriction in that direction)

---

## CLI Commands

```bash
# List enabled plugins for a project
nexussim-daemon list-plugins "D:/Projects/TestRobot"

# Discover plugins in a directory (external plugin store)
nexussim-daemon discover-plugins "D:/Plugins"

# Validate all enabled plugin manifests
nexussim-daemon validate-plugins "D:/Projects/TestRobot"
```

---

## Test Coverage

10 tests in `daemon/tests/plugin_engine_tests.cpp`:

1. Load empty enabled plugins file (no enabled-plugins.json)
2. Discover a valid plugin manifest
3. Detect invalid manifest JSON
4. Detect missing required manifest field (`pluginId`)
5. Detect duplicate plugin ID in enabled list
6. Detect incompatible NexusSim version (maxVersion < current)
7. Reject path traversal contribution (`../../escape.json`)
8. Collect valid component contribution from an enabled plugin
9. Disabled plugin contributes nothing
10. Missing plugin localPath produces `plugin.manifest_not_found` diagnostic

---

## Known MVP Limitations

- No code execution — plugins contribute JSON data only.
- No marketplace or network download support.
- No plugin dependency resolution between plugins.
- No hot-reload; restart required to pick up new plugins.
- `weakly_canonical` path safety does not resolve symlinks on non-existent paths — symlink attacks are possible in edge cases.
- Plugin version ranges do not support pre-release identifiers (`-rc1`, `-alpha`).
