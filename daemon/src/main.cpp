#include <filesystem>
#include <iostream>
#include <string>

#include <nexussim/version.hpp>

#include <nexussim/core/EngineStatus.hpp>
#include <nexussim/diagnostics/DiagnosticsEngine.hpp>
#include <nexussim/electrical/ElectricalEngine.hpp>
#include <nexussim/electrical/ElectricalPowerEngine.hpp>
#include <nexussim/power/PowerEngine.hpp>
#include <nexussim/graph/HardwareGraphEngine.hpp>
#include <nexussim/inference/CodeHardwareInferenceEngine.hpp>
#include <nexussim/physical/PhysicalLayoutEngine.hpp>
#include <nexussim/project/ProjectEngine.hpp>
#include <nexussim/registry/ComponentRegistryEngine.hpp>
#include <nexussim/simulation/SimulationRuntime.hpp>
#include <nexussim/simulation/SimulationRuntimeEngine.hpp>
#include <nexussim/thermal/ThermalCoolingEngine.hpp>
#include <nexussim/toolchain/ToolchainEngine.hpp>
#include <nexussim/firmware/FirmwareEngine.hpp>
#include <nexussim/network/NetworkEngine.hpp>
#include <nexussim/plugin/PluginEngine.hpp>
#include <nexussim/mcp/McpServerEngine.hpp>
#include <nexussim/mcp/McpTypes.hpp>
#include <nexussim/importexport/ImportExportEngine.hpp>
#include <nexussim/importexport/ImportExportTypes.hpp>
#include <nexussim/diagnostics/DiagnosticConverters.hpp>

namespace {

void printHelp() {
  std::cout
      << "NexusSim Daemon " << nexussim::VERSION << "\n"
      << "Usage: nexussim_daemon [OPTION | COMMAND [ARGS]]\n"
      << "\n"
      << "Options:\n"
      << "  --health                          Show daemon health (JSON)\n"
      << "  --engines                         Show all engine statuses (JSON)\n"
      << "  --version                         Show version\n"
      << "  --json                            Emit machine-readable JSON output\n"
      << "                                    (supported by: create-project,\n"
      << "                                     open-project,\n"
      << "                                     validate-project,\n"
      << "                                     validate-electrical,\n"
      << "                                     validate-all,\n"
      << "                                     diagnostics-summary,\n"
      << "                                     runtime-snapshot,\n"
      << "                                     network-topology)\n"
      << "  --help, -h                        Show this help message\n"
      << "\n"
      << "Project commands:\n"
      << "  create-project <parent-dir> <name>   Create a new NexusSim project\n"
      << "  open-project   <project-path>        Open and verify a project\n"
      << "  validate-project <project-path>      Validate project structure\n"
      << "\n"
      << "Component registry commands:\n"
      << "  list-components [--registry <path>]                    List all loaded components\n"
      << "  search-components [--category <cat>] [--tag <tag>]\n"
      << "                    [--pin-type <type>] [--name <str>]\n"
      << "                    [--registry <path>]                   Search components\n"
      << "  show-component <id> [--registry <path>]                Show a component by ID\n"
      << "  validate-components <project-path> [--registry <path>] Validate project components\n"
      << "\n"
      << "Electrical engine commands:\n"
      << "  validate-electrical <project-path> [--registry <path>]  Validate schematic electrical rules\n"
      << "  list-electrical-components <project-path>               List component instances in schematic\n"
      << "  list-nets <project-path>                                List nets in schematic\n"
      << "\n"
      << "Power engine commands:\n"
      << "  analyze-power   <project-path> [--registry <path>]  Analyze power: current draw, runtime\n"
      << "  validate-power  <project-path> [--registry <path>]  Validate power architecture rules\n"
      << "  power-report    <project-path> [--registry <path>]  Full power report\n"
      << "\n"
      << "Diagnostics commands:\n"
      << "  validate-all        <project-path> [--registry <path>] [--json]\n"
      << "                                      Run all engines, aggregate diagnostics,\n"
      << "                                      persist to simulation/diagnostics.json\n"
      << "  diagnostics         <project-path>  List all diagnostics sorted by severity\n"
      << "  diagnostics-summary <project-path>  Show diagnostic counts by severity\n"
      << "  clear-diagnostics   <project-path>  Clear all saved diagnostics\n"
      << "\n"
      << "Firmware commands:\n"
      << "  detect-firmware  <project-path>               Scan firmware/ for projects\n"
      << "  firmware-targets <project-path>               List firmware targets from runtime.json\n"
      << "  build-firmware   <project-path> <target-id>   Build a firmware target\n"
      << "\n"
      << "Simulation runtime commands:\n"
      << "  runtime-start    <project-path>               Load, start, and snapshot runtime\n"
      << "  runtime-snapshot <project-path>               Load and snapshot runtime (NotStarted)\n"
      << "  runtime-tick     <project-path> <ms>          Load, start, tick for <ms>ms, snapshot\n"
      << "\n"
      << "Network engine commands:\n"
      << "  validate-network  <project-path>                      Validate network topology\n"
      << "  network-topology  <project-path>                      Show networks and nodes\n"
      << "  network-path      <project-path> <from-id> <to-id>   Resolve path between nodes\n"
      << "\n"
      << "Plugin engine commands:\n"
      << "  list-plugins      <project-path>       List enabled plugins for a project\n"
      << "  discover-plugins  <plugin-directory>   Discover plugins in a directory\n"
      << "  validate-plugins  <project-path>       Validate enabled plugin manifests\n"
      << "\n"
      << "MCP engine commands:\n"
      << "  mcp-list-tools      <project-path>                        List available MCP tools\n"
      << "  mcp-list-resources  <project-path>                        List available MCP resources\n"
      << "  mcp-call            <project-path> <tool-name> <json>     Call an MCP tool\n"
      << "  mcp-read-resource   <project-path> <uri>                  Read an MCP resource\n"
      << "\n"
      << "Import/export commands:\n"
      << "  export-project      <project-path> <archive-path>         Export project to .nxs archive\n"
      << "  import-project      <archive-path> <target-parent-dir>    Import .nxs archive into directory\n"
      << "  export-diagnostics  <project-path> <output.json>          Export diagnostics as JSON\n"
      << "\n"
      << "If --registry is omitted, the built-in registry is searched relative to the\n"
      << "working directory: registry/components/builtin-components.json\n";
}

void printHealth() {
  std::cout << "{\n"
            << "  \"status\": \"ok\",\n"
            << "  \"service\": \"nexussim-daemon\",\n"
            << "  \"version\": \"" << nexussim::VERSION << "\",\n"
            << "  \"timestamp\": \"" << nexussim::BUILD_DATE << " "
            << nexussim::BUILD_TIME << "\"\n"
            << "}\n";
}

void printVersion() {
  std::cout << "NexusSim Daemon " << nexussim::VERSION << "\n"
            << "Build: " << nexussim::BUILD_DATE << " "
            << nexussim::BUILD_TIME << "\n";
}

// Check whether --json flag is present in argv.
bool hasJsonFlag(int argc, char* argv[]) {
  for (int i = 1; i < argc; ++i) {
    if (std::string(argv[i]) == "--json") return true;
  }
  return false;
}

std::string jsonEscape(const std::string& s) {
  std::string out;
  out.reserve(s.size());
  for (char c : s) {
    switch (c) {
      case '"':  out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\n': out += "\\n";  break;
      case '\r': out += "\\r";  break;
      case '\t': out += "\\t";  break;
      default:   out += c;
    }
  }
  return out;
}

// Emit a standard JSON envelope on stdout.
//   success    — overall command result
//   command    — the CLI command name
//   dataJson   — pre-serialized JSON for "data" (pass "{}" when empty)
//   errors     — list of {code, message} pairs
void printJsonResult(bool success,
                     const std::string& command,
                     const std::string& dataJson,
                     const std::vector<std::pair<std::string,std::string>>& errors = {}) {
  std::cout << "{\n"
            << "  \"success\": " << (success ? "true" : "false") << ",\n"
            << "  \"command\": \"" << jsonEscape(command) << "\",\n"
            << "  \"data\": " << dataJson << ",\n"
            << "  \"errors\": [";
  for (std::size_t i = 0; i < errors.size(); ++i) {
    std::cout << "\n    {\"code\":\"" << jsonEscape(errors[i].first)
              << "\",\"message\":\"" << jsonEscape(errors[i].second) << "\"}";
    if (i + 1 < errors.size()) std::cout << ",";
  }
  std::cout << (errors.empty() ? "" : "\n  ") << "]\n}\n";
}

void printEngineEntry(const nexussim::core::EngineStatus& s, bool isLast) {
  std::cout << "    {\n"
            << "      \"name\": \""    << jsonEscape(s.name)    << "\",\n"
            << "      \"state\": \""   << nexussim::core::engineStateToString(s.state) << "\",\n"
            << "      \"version\": \"" << jsonEscape(s.version) << "\",\n"
            << "      \"message\": \"" << jsonEscape(s.message) << "\"\n"
            << "    }" << (isLast ? "" : ",") << "\n";
}

void printEngines() {
  nexussim::project::ProjectEngine      projectEngine;
  nexussim::graph::HardwareGraphEngine  graphEngine;
  nexussim::electrical::ElectricalPowerEngine electricalPowerEngine;
  nexussim::electrical::ElectricalEngine      electricalEngine;
  nexussim::power::PowerEngine                powerEngine;
  nexussim::physical::PhysicalLayoutEngine    physicalEngine;
  nexussim::thermal::ThermalCoolingEngine     thermalEngine;
  nexussim::simulation::SimulationRuntimeEngine simulationEngine;
  nexussim::diagnostics::DiagnosticsEngine     diagnosticsEngine;
  nexussim::toolchain::ToolchainEngine         toolchainEngine;
  nexussim::inference::CodeHardwareInferenceEngine inferenceEngine;
  nexussim::registry::ComponentRegistryEngine  registryEngine;
  nexussim::firmware::FirmwareEngine           firmwareEngine;
  nexussim::network::NetworkEngine             networkEngine;
  nexussim::plugin::PluginEngine               pluginEngine;
  nexussim::mcp::McpServerEngine               mcpEngine;
  nexussim::importexport::ImportExportEngine   importExportEngine;

  const nexussim::core::EngineStatus statuses[] = {
      projectEngine.status(),          graphEngine.status(),
      electricalPowerEngine.status(),  electricalEngine.status(),
      powerEngine.status(),
      physicalEngine.status(),         thermalEngine.status(),
      simulationEngine.status(),       diagnosticsEngine.status(),
      toolchainEngine.status(),        inferenceEngine.status(),
      registryEngine.status(),         firmwareEngine.status(),
      networkEngine.status(),          pluginEngine.status(),
      mcpEngine.status(),              importExportEngine.status(),
  };
  constexpr std::size_t total = std::size(statuses);

  std::cout << "{\n"
            << "  \"daemon\": {\n"
            << "    \"version\": \"" << nexussim::VERSION << "\"\n"
            << "  },\n"
            << "  \"engines\": [\n";
  for (std::size_t i = 0; i < total; ++i) {
    printEngineEntry(statuses[i], i + 1 == total);
  }
  std::cout << "  ]\n"
            << "}\n";
}

// ── JSON serialization helpers for promoted commands ──────────────────────────

// Serialize a RuntimeStateSnapshot to a JSON object string.
std::string runtimeSnapshotToJson(
    const std::string& projectPath,
    const nexussim::simulation::RuntimeStateSnapshot& snap) {
  std::string j = "{";
  j += "\"projectPath\":\"" + jsonEscape(projectPath) + "\"";
  j += ",\"state\":\"" + std::string(nexussim::simulation::runtimeStateToString(snap.state)) + "\"";
  j += ",\"currentTick\":" + std::to_string(snap.currentTick);
  j += ",\"elapsedMs\":" + std::to_string(snap.elapsedMs);

  // components
  j += ",\"components\":[";
  for (std::size_t i = 0; i < snap.components.size(); ++i) {
    const auto& c = snap.components[i];
    j += "{\"instanceId\":\"" + jsonEscape(c.instanceId) + "\"";
    j += ",\"componentId\":\"" + jsonEscape(c.componentId) + "\"";
    j += ",\"simulationModel\":\"" + std::string(nexussim::simulation::simulationModelToString(c.simulationModel)) + "\"";
    j += ",\"supported\":" + std::string(c.supported ? "true" : "false");
    if (c.led.has_value()) {
      j += ",\"led\":{\"on\":" + std::string(c.led->on ? "true" : "false");
      j += ",\"brightness\":" + std::to_string(c.led->brightness) + "}";
    }
    if (c.button.has_value()) {
      j += ",\"button\":{\"pressed\":" + std::string(c.button->pressed ? "true" : "false") + "}";
    }
    if (c.servo.has_value()) {
      j += ",\"servo\":{\"targetAngleDeg\":" + std::to_string(c.servo->targetAngleDeg) + "}";
    }
    if (c.dcMotor.has_value()) {
      j += ",\"dcMotor\":{\"running\":" + std::string(c.dcMotor->running ? "true" : "false");
      j += ",\"speed\":" + std::to_string(c.dcMotor->speed) + "}";
    }
    if (c.ultrasonic.has_value()) {
      j += ",\"ultrasonic\":{\"distanceCm\":" + std::to_string(c.ultrasonic->distanceCm) + "}";
    }
    j += "}";
    if (i + 1 < snap.components.size()) j += ",";
  }
  j += "]";

  // nets — runtime.json topology not currently in snapshot; emit empty array
  j += ",\"nets\":[]";

  // recentEvents
  j += ",\"recentEvents\":[";
  for (std::size_t i = 0; i < snap.recentEvents.size(); ++i) {
    const auto& e = snap.recentEvents[i];
    j += "{\"tick\":" + std::to_string(e.tick);
    j += ",\"instanceId\":\"" + jsonEscape(e.instanceId) + "\"";
    j += ",\"detail\":\"" + jsonEscape(e.detail) + "\"}";
    if (i + 1 < snap.recentEvents.size()) j += ",";
  }
  j += "]";

  // diagnostics
  j += ",\"diagnostics\":[";
  for (std::size_t i = 0; i < snap.diagnostics.size(); ++i) {
    const auto& d = snap.diagnostics[i];
    j += "{\"severity\":\"" + std::string(nexussim::simulation::runtimeDiagSeverityToString(d.severity)) + "\"";
    j += ",\"code\":\"" + jsonEscape(d.code) + "\"";
    j += ",\"message\":\"" + jsonEscape(d.message) + "\"";
    if (!d.suggestedFix.empty()) {
      j += ",\"suggestedFix\":\"" + jsonEscape(d.suggestedFix) + "\"";
    }
    j += "}";
    if (i + 1 < snap.diagnostics.size()) j += ",";
  }
  j += "]";

  j += "}";
  return j;
}

// Serialize workspace directory paths (returns a complete JSON object string).
std::string workspaceDirsToJson(const nexussim::project::ProjectWorkspace& ws) {
  std::string j = "{";
  j += "\"hardwareDir\":\""    + jsonEscape(ws.hardwareDir.string())   + "\"";
  j += ",\"physicalDir\":\""   + jsonEscape(ws.physicalDir.string())   + "\"";
  j += ",\"firmwareDir\":\""   + jsonEscape(ws.firmwareDir.string())   + "\"";
  j += ",\"simulationDir\":\"" + jsonEscape(ws.simulationDir.string()) + "\"";
  j += ",\"componentsDir\":\"" + jsonEscape(ws.componentsDir.string()) + "\"";
  j += ",\"pluginsDir\":\""    + jsonEscape(ws.pluginsDir.string())    + "\"";
  j += ",\"assetsDir\":\""     + jsonEscape(ws.assetsDir.string())     + "\"";
  j += "}";
  return j;
}

// Serialize the project metadata block.
std::string projectMetaToJson(const nexussim::project::ProjectMetadata& pm) {
  std::string j = "{";
  j += "\"id\":\""         + jsonEscape(pm.id)         + "\"";
  j += ",\"name\":\""      + jsonEscape(pm.name)        + "\"";
  j += ",\"version\":\""   + jsonEscape(pm.version)     + "\"";
  j += ",\"createdAt\":\"" + jsonEscape(pm.createdAt)   + "\"";
  j += ",\"modifiedAt\":\"" + jsonEscape(pm.modifiedAt) + "\"";
  j += "}";
  return j;
}

// --- Project commands ---

int cmdCreateProject(const std::string& parentDir, const std::string& projectName,
                     bool jsonMode) {
  nexussim::project::ProjectEngine engine;
  nexussim::project::CreateProjectRequest req;
  req.parentDirectory = parentDir;
  req.projectName     = projectName;

  const auto result = engine.createProject(req);

  if (jsonMode) {
    if (!result.success) {
      printJsonResult(false, "create-project", "null",
                      {{result.errorCode, result.errorMessage}});
      return 1;
    }
    const auto wsResult = engine.resolveProjectPaths(result.projectPath.string());
    const std::string manifestPath =
        (result.projectPath / "nexus.project.json").string();

    std::string data = "{";
    data += "\"projectPath\":\"" + jsonEscape(result.projectPath.string()) + "\"";
    data += ",\"manifestPath\":\"" + jsonEscape(manifestPath) + "\"";
    if (result.manifest.has_value()) {
      data += ",\"project\":" + projectMetaToJson(result.manifest->project);
    } else {
      data += ",\"project\":null";
    }
    data += ",\"workspace\":";
    if (wsResult.isOk()) {
      data += workspaceDirsToJson(wsResult.value()) + "}";
    } else {
      data += "{}";
    }
    data += "}";
    printJsonResult(true, "create-project", data);
    return 0;
  }

  if (result.success) {
    std::cout << "Project created: " << result.projectPath.string() << "\n";
    if (result.manifest.has_value()) {
      const auto& m = *result.manifest;
      std::cout << "  Name:    " << m.project.name << "\n"
                << "  ID:      " << m.project.id   << "\n"
                << "  Created: " << m.project.createdAt << "\n";
    }
    return 0;
  }
  std::cerr << "Error [" << result.errorCode << "]: "
            << result.errorMessage << "\n";
  return 1;
}

int cmdOpenProject(const std::string& projectPath, bool jsonMode) {
  nexussim::project::ProjectEngine engine;
  const auto result = engine.openProject(projectPath);

  if (jsonMode) {
    if (!result.success) {
      printJsonResult(false, "open-project", "null",
                      {{result.errorCode, result.errorMessage}});
      return 1;
    }
    const auto wsResult  = engine.resolveProjectPaths(result.projectPath.string());
    const auto valResult = engine.validateProject(result.projectPath);
    const std::string manifestPath =
        (result.projectPath / "nexus.project.json").string();

    std::string data = "{";
    data += "\"projectPath\":\"" + jsonEscape(result.projectPath.string()) + "\"";
    data += ",\"manifestPath\":\"" + jsonEscape(manifestPath) + "\"";
    if (result.manifest.has_value()) {
      data += ",\"project\":" + projectMetaToJson(result.manifest->project);
    } else {
      data += ",\"project\":null";
    }

    // workspace — include engine-specific file paths on open
    data += ",\"workspace\":";
    if (wsResult.isOk()) {
      const auto& ws = wsResult.value();
      std::string wj = workspaceDirsToJson(ws);
      // Remove closing brace, add file paths
      wj.pop_back();
      wj += ",\"topologyFile\":\""       + jsonEscape(ws.topologyPath.string())       + "\"";
      wj += ",\"schematicFile\":\""      + jsonEscape(ws.schematicPath.string())      + "\"";
      wj += ",\"physicalLayoutFile\":\"" + jsonEscape(ws.physicalLayoutPath.string()) + "\"";
      wj += ",\"runtimeFile\":\""        + jsonEscape(ws.runtimePath.string())        + "\"";
      wj += ",\"diagnosticsFile\":\""    + jsonEscape(ws.diagnosticsPath.string())    + "\"";
      wj += ",\"networkFile\":\""        + jsonEscape((ws.simulationDir / "network.json").string()) + "\"";
      wj += ",\"localComponentsFile\":\"" + jsonEscape(ws.localComponentsPath.string()) + "\"";
      wj += ",\"enabledPluginsFile\":\"" + jsonEscape(ws.enabledPluginsPath.string()) + "\"";
      wj += "}";
      data += wj;
    } else {
      data += "{}";
    }

    // validation summary
    data += ",\"validation\":{";
    data += "\"valid\":" + std::string(valResult.valid ? "true" : "false");
    data += ",\"errors\":[";
    for (std::size_t i = 0; i < valResult.errors.size(); ++i) {
      data += "\"" + jsonEscape(valResult.errors[i]) + "\"";
      if (i + 1 < valResult.errors.size()) data += ",";
    }
    data += "],\"warnings\":[";
    for (std::size_t i = 0; i < valResult.warnings.size(); ++i) {
      data += "\"" + jsonEscape(valResult.warnings[i]) + "\"";
      if (i + 1 < valResult.warnings.size()) data += ",";
    }
    data += "]}";

    data += "}";
    printJsonResult(true, "open-project", data);
    return 0;
  }

  if (result.success) {
    std::cout << "Project opened: " << result.projectPath.string() << "\n";
    if (result.manifest.has_value()) {
      const auto& m = *result.manifest;
      std::cout << "  Name:     " << m.project.name        << "\n"
                << "  ID:       " << m.project.id          << "\n"
                << "  Modified: " << m.project.modifiedAt  << "\n";
    }
    return 0;
  }
  std::cerr << "Error [" << result.errorCode << "]: "
            << result.errorMessage << "\n";
  return 1;
}

int cmdValidateProject(const std::string& projectPath, bool jsonMode) {
  nexussim::project::ProjectEngine engine;
  const auto result = engine.validateProject(projectPath);

  if (jsonMode) {
    std::string errArray = "[";
    for (std::size_t i = 0; i < result.errors.size(); ++i) {
      errArray += "\"" + jsonEscape(result.errors[i]) + "\"";
      if (i + 1 < result.errors.size()) errArray += ",";
    }
    errArray += "]";
    std::string warnArray = "[";
    for (std::size_t i = 0; i < result.warnings.size(); ++i) {
      warnArray += "\"" + jsonEscape(result.warnings[i]) + "\"";
      if (i + 1 < result.warnings.size()) warnArray += ",";
    }
    warnArray += "]";
    const std::string data = "{\"valid\":" + std::string(result.valid ? "true" : "false") +
                             ",\"projectPath\":\"" + jsonEscape(projectPath) + "\"" +
                             ",\"errors\":" + errArray +
                             ",\"warnings\":" + warnArray + "}";
    std::vector<std::pair<std::string,std::string>> errs;
    if (!result.valid) errs.push_back({"PROJECT_INVALID", "Project validation failed."});
    printJsonResult(result.valid, "validate-project", data, errs);
    return result.valid ? 0 : 1;
  }

  if (result.valid) {
    std::cout << "Project is valid: " << projectPath << "\n";
  } else {
    std::cerr << "Project validation failed: " << projectPath << "\n";
  }

  if (!result.errors.empty()) {
    std::cerr << "Errors (" << result.errors.size() << "):\n";
    for (const auto& e : result.errors) {
      std::cerr << "  [error] " << e << "\n";
    }
  }
  if (!result.warnings.empty()) {
    std::ostream& warnOut = result.valid ? std::cout : std::cerr;
    warnOut << "Warnings (" << result.warnings.size() << "):\n";
    for (const auto& w : result.warnings) {
      warnOut << "  [warn] " << w << "\n";
    }
  }

  return result.valid ? 0 : 1;
}

// ---------------------------------------------------------------------------
// Registry helpers
// ---------------------------------------------------------------------------

// Try to locate builtin-components.json relative to CWD or one level up.
std::filesystem::path findDefaultRegistry() {
  for (const char* rel : {
           "registry/components/builtin-components.json",
           "../registry/components/builtin-components.json",
           "../../registry/components/builtin-components.json",
       }) {
    std::filesystem::path p{rel};
    std::error_code ec;
    if (std::filesystem::exists(p, ec)) {
      return p;
    }
  }
  return {};
}

// Parse flags from argv. Returns the value for --flag, or "" if absent.
std::string parseFlag(int argc, char* argv[], const std::string& flag) {
  for (int i = 1; i < argc - 1; ++i) {
    if (std::string(argv[i]) == flag) {
      return argv[i + 1];
    }
  }
  return {};
}

// Load a registry from an optional explicit path, falling back to the default.
// Returns the loaded engine; prints a warning to stderr if nothing was loaded.
nexussim::registry::ComponentRegistryEngine loadRegistry(
    const std::string& explicitPath) {
  nexussim::registry::ComponentRegistryEngine engine;

  const std::filesystem::path path =
      explicitPath.empty() ? findDefaultRegistry()
                           : std::filesystem::path(explicitPath);

  if (path.empty()) {
    std::cerr << "Warning: No built-in registry found. "
                 "Use --registry <path> to specify one.\n";
    return engine;
  }

  const auto result = engine.loadFromFile(path);
  if (!result.success) {
    std::cerr << "Error loading registry '" << path.string()
              << "': " << result.errorMessage << "\n";
  } else if (result.loadedCount > 0) {
    std::cerr << "Loaded " << result.loadedCount << " component(s) from "
              << path.string() << "\n";
  }
  for (const auto& d : result.diagnostics) {
    std::cerr << "  ["
              << nexussim::diagnostics::diagnosticSeverityToString(d.severity)
              << "] " << d.message << "\n";
  }
  return engine;
}

// --- Component registry commands ---

int cmdListComponents(const std::string& registryPath, bool jsonMode) {
  const auto engine = loadRegistry(registryPath);
  const auto components = engine.listAllComponents();
  if (jsonMode) {
    std::string arr = "[";
    for (std::size_t i = 0; i < components.size(); ++i) {
      const auto& c = components[i];
      if (i) arr += ",";
      arr += "{\"id\":\""       + jsonEscape(c.id)       + "\""
             ",\"name\":\""     + jsonEscape(c.name)     + "\""
             ",\"category\":\"" + jsonEscape(c.category) + "\"}";
    }
    arr += "]";
    printJsonResult(true, "list-components", "{\"components\":" + arr + "}");
    return 0;
  }
  std::cout << "Components (" << components.size() << "):\n";
  for (const auto& c : components) {
    std::cout << "  " << c.id << "  [" << c.category << "]  " << c.name
              << "\n";
  }
  return 0;
}

int cmdSearchComponents(int argc, char* argv[]) {
  const std::string category  = parseFlag(argc, argv, "--category");
  const std::string tag       = parseFlag(argc, argv, "--tag");
  const std::string pinType   = parseFlag(argc, argv, "--pin-type");
  const std::string name      = parseFlag(argc, argv, "--name");
  const std::string registry  = parseFlag(argc, argv, "--registry");

  const auto engine = loadRegistry(registry);

  nexussim::registry::ComponentSearchQuery q;
  q.categoryPrefix = category;
  q.tag            = tag;
  q.pinType        = pinType;
  q.nameContains   = name;

  const auto result = engine.searchComponents(q);
  std::cout << "Found " << result.totalCount << " component(s):\n";
  for (const auto& c : result.components) {
    std::cout << "  " << c.id << "  [" << c.category << "]  " << c.name
              << "\n";
  }
  return 0;
}

int cmdShowComponent(const std::string& componentId,
                     const std::string& registryPath) {
  const auto engine = loadRegistry(registryPath);
  const auto result = engine.getComponentById(componentId);
  if (!result.found) {
    std::cerr << "Error: " << result.errorMessage << "\n";
    return 1;
  }
  const auto& c = *result.component;
  std::cout << "ID:          " << c.id              << "\n"
            << "Name:        " << c.name            << "\n"
            << "Category:    " << c.category        << "\n"
            << "Description: " << c.description     << "\n"
            << "Simulation:  " << c.simulationLevel << "\n"
            << "Status:      " << c.validationStatus << "\n";
  std::cout << "Tags:       ";
  for (const auto& t : c.tags) {
    std::cout << " " << t;
  }
  std::cout << "\n";
  std::cout << "Pins (" << c.pins.size() << "):\n";
  for (const auto& p : c.pins) {
    std::cout << "  " << p.id << "  type=" << p.type
              << "  voltage=" << p.voltage << "V\n";
  }
  if (!c.validationIssues.empty()) {
    std::cout << "Known issues (" << c.validationIssues.size() << "):\n";
    for (const auto& issue : c.validationIssues) {
      std::cout << "  - " << issue << "\n";
    }
  }
  return 0;
}

int cmdValidateComponents(const std::string& projectPath,
                          const std::string& registryPath) {
  auto engine = loadRegistry(registryPath);

  const auto localResult = engine.loadProjectComponents(projectPath);
  if (!localResult.success && !localResult.errorCode.empty()) {
    std::cerr << "Error loading project components [" << localResult.errorCode
              << "]: " << localResult.errorMessage << "\n";
    return 1;
  }

  bool hasErrors = false;
  const auto allDiags = [&]() -> std::vector<nexussim::diagnostics::Diagnostic> {
    std::vector<nexussim::diagnostics::Diagnostic> combined;
    for (const auto& d : localResult.diagnostics) {
      combined.push_back(d);
    }
    return combined;
  }();

  if (allDiags.empty()) {
    std::cout << "No component registry issues found for project: "
              << projectPath << "\n";
    std::cout << "Total components available: " << engine.componentCount()
              << "\n";
    return 0;
  }

  std::cout << "Component registry diagnostics (" << allDiags.size()
            << "):\n";
  for (const auto& d : allDiags) {
    const bool isErr =
        d.severity == nexussim::diagnostics::DiagnosticSeverity::Error;
    if (isErr) {
      hasErrors = true;
    }
    std::cout << "  ["
              << nexussim::diagnostics::diagnosticSeverityToString(d.severity)
              << "] " << d.message << "\n";
    if (!d.reason.empty()) {
      std::cout << "    Reason: " << d.reason << "\n";
    }
    if (!d.suggestedFix.empty()) {
      std::cout << "    Fix:    " << d.suggestedFix << "\n";
    }
  }
  std::cout << "Total components available: " << engine.componentCount()
            << "\n";
  return hasErrors ? 1 : 0;
}

// ── Electrical engine commands ────────────────────────────────────────────────

const char* electricalSeverityLabel(
    nexussim::electrical::ElectricalDiagnosticSeverity s) {
  switch (s) {
    case nexussim::electrical::ElectricalDiagnosticSeverity::Error:   return "error";
    case nexussim::electrical::ElectricalDiagnosticSeverity::Warning: return "warning";
    case nexussim::electrical::ElectricalDiagnosticSeverity::Info:    return "info";
  }
  return "info";
}

int cmdValidateElectrical(const std::string& projectPath,
                          const std::string& registryPath,
                          bool jsonMode) {
  auto registry = loadRegistry(registryPath);

  nexussim::electrical::ElectricalEngine engine(&registry);
  const auto lr = engine.loadProject(projectPath);
  if (!lr.success) {
    if (jsonMode) {
      printJsonResult(false, "validate-electrical", "null",
                      {{lr.errorCode, lr.errorMessage}});
    } else {
      std::cerr << "Error [" << lr.errorCode << "]: " << lr.errorMessage << "\n";
    }
    return 1;
  }

  const auto vr = engine.validate();
  bool hasErrors = false;
  for (const auto& d : vr.diagnostics) {
    if (d.severity == nexussim::electrical::ElectricalDiagnosticSeverity::Error) {
      hasErrors = true;
    }
  }

  if (jsonMode) {
    std::string diagArray = "[";
    for (std::size_t i = 0; i < vr.diagnostics.size(); ++i) {
      const auto& d = vr.diagnostics[i];
      diagArray += "{\"severity\":\"" + std::string(electricalSeverityLabel(d.severity)) + "\""
                   ",\"code\":\"" + jsonEscape(d.code) + "\""
                   ",\"message\":\"" + jsonEscape(d.message) + "\"}";
      if (i + 1 < vr.diagnostics.size()) diagArray += ",";
    }
    diagArray += "]";
    const std::string data =
        "{\"valid\":" + std::string(!hasErrors ? "true" : "false") +
        ",\"diagnostics\":" + diagArray + "}";
    printJsonResult(!hasErrors, "validate-electrical", data,
                    hasErrors ? std::vector<std::pair<std::string,std::string>>{
                        {"ELECTRICAL_ERRORS", "Electrical validation produced errors."}} :
                        std::vector<std::pair<std::string,std::string>>{});
    return hasErrors ? 1 : 0;
  }

  if (vr.diagnostics.empty()) {
    std::cout << "No electrical issues found: " << projectPath << "\n";
    return 0;
  }

  std::cout << "Electrical diagnostics (" << vr.diagnostics.size() << "):\n";
  for (const auto& d : vr.diagnostics) {
    std::cout << "  [" << electricalSeverityLabel(d.severity) << "] "
              << d.code << ": " << d.message << "\n";
    if (d.instanceId.has_value()) {
      std::cout << "    Instance: " << *d.instanceId << "\n";
    }
    if (d.netId.has_value()) {
      std::cout << "    Net: " << *d.netId << "\n";
    }
  }
  return hasErrors ? 1 : 0;
}

int cmdListElectricalComponents(const std::string& projectPath) {
  nexussim::electrical::ElectricalEngine engine;
  const auto lr = engine.loadProject(projectPath);
  if (!lr.success) {
    std::cerr << "Error [" << lr.errorCode << "]: " << lr.errorMessage << "\n";
    return 1;
  }
  const auto comps = engine.listComponents();
  std::cout << "Component instances (" << comps.size() << "):\n";
  for (const auto& c : comps) {
    std::cout << "  " << c.instanceId << "  [" << c.componentId << "]";
    if (!c.displayName.empty()) {
      std::cout << "  \"" << c.displayName << "\"";
    }
    std::cout << "\n";
  }
  return 0;
}

int cmdListNets(const std::string& projectPath) {
  nexussim::electrical::ElectricalEngine engine;
  const auto lr = engine.loadProject(projectPath);
  if (!lr.success) {
    std::cerr << "Error [" << lr.errorCode << "]: " << lr.errorMessage << "\n";
    return 1;
  }
  const auto nets = engine.listNets();
  std::cout << "Nets (" << nets.size() << "):\n";
  for (const auto& n : nets) {
    std::cout << "  " << n.netId << "  [" << n.type << "]  \"" << n.name << "\""
              << "  connections=" << n.connections.size() << "\n";
    for (const auto& ref : n.connections) {
      std::cout << "    " << ref.instanceId << "." << ref.pin << "\n";
    }
  }
  return 0;
}

// ── Power engine commands ─────────────────────────────────────────────────────

int cmdAnalyzePower(const std::string& projectPath, const std::string& registryPath) {
  auto registry = loadRegistry(registryPath);
  nexussim::power::PowerEngine engine(&registry);

  const auto lr = engine.loadProject(projectPath);
  if (!lr.success) {
    std::cerr << "Error [" << lr.errorCode << "]: " << lr.errorMessage << "\n";
    return 1;
  }

  const auto analysis = engine.analyze();
  std::cout << "Power analysis: " << projectPath << "\n"
            << "  Typical current: " << analysis.typicalCurrentA << " A\n"
            << "  Peak current:    " << analysis.peakCurrentA    << " A\n";
  if (analysis.estimatedRuntimeMinutes > 0.0) {
    std::cout << "  Estimated runtime: "
              << static_cast<int>(analysis.estimatedRuntimeMinutes) << " minutes\n";
  } else {
    std::cout << "  Estimated runtime: N/A (no battery with capacity data, or no load)\n";
  }
  return 0;
}

int cmdValidatePower(const std::string& projectPath, const std::string& registryPath) {
  auto registry = loadRegistry(registryPath);
  nexussim::power::PowerEngine engine(&registry);

  const auto lr = engine.loadProject(projectPath);
  if (!lr.success) {
    std::cerr << "Error [" << lr.errorCode << "]: " << lr.errorMessage << "\n";
    return 1;
  }

  const auto vr = engine.validate();
  if (vr.diagnostics.empty()) {
    std::cout << "No power issues found: " << projectPath << "\n";
    return 0;
  }

  bool hasErrors = false;
  std::cout << "Power diagnostics (" << vr.diagnostics.size() << "):\n";
  for (const auto& d : vr.diagnostics) {
    if (d.severity == nexussim::power::PowerDiagnosticSeverity::Error) hasErrors = true;
    std::cout << "  ["
              << nexussim::power::powerDiagnosticSeverityToString(d.severity) << "] "
              << d.code << ": " << d.message << "\n";
    if (!d.reason.empty()) {
      std::cout << "    Reason: " << d.reason << "\n";
    }
    if (!d.suggestedFix.empty()) {
      std::cout << "    Fix:    " << d.suggestedFix << "\n";
    }
  }
  return hasErrors ? 1 : 0;
}

int cmdPowerReport(const std::string& projectPath, const std::string& registryPath) {
  auto registry = loadRegistry(registryPath);
  nexussim::power::PowerEngine engine(&registry);

  const auto lr = engine.loadProject(projectPath);
  if (!lr.success) {
    std::cerr << "Error [" << lr.errorCode << "]: " << lr.errorMessage << "\n";
    return 1;
  }

  engine.analyze();
  const auto report = engine.generateReport();

  std::cout << "Power report: " << projectPath << "\n";
  std::cout << "Power sources (" << report.sources.size() << "):\n";
  for (const auto& s : report.sources) {
    std::cout << "  " << s.instanceId << "  " << s.nominalVoltageV << " V";
    if (s.battery.has_value()) {
      std::cout << "  capacity=" << s.battery->capacityMah << " mAh"
                << "  max=" << s.battery->maxDischargeCurrentA << " A";
    }
    std::cout << "\n";
  }
  std::cout << "Voltage rails (" << report.rails.size() << "):\n";
  for (const auto& r : report.rails) {
    std::cout << "  " << r.railId << "  " << r.voltage << " V  max=" << r.maxCurrentA << " A\n";
  }
  std::cout << "Consumers (" << report.consumers.size() << "):\n";
  for (const auto& c : report.consumers) {
    std::cout << "  " << c.instanceId << "  typical=" << c.typicalCurrentA
              << " A  peak=" << c.peakCurrentA << " A\n";
  }
  std::cout << "Analysis:\n"
            << "  Typical: " << report.analysis.typicalCurrentA << " A\n"
            << "  Peak:    " << report.analysis.peakCurrentA    << " A\n";
  if (report.analysis.estimatedRuntimeMinutes > 0.0) {
    std::cout << "  Runtime: "
              << static_cast<int>(report.analysis.estimatedRuntimeMinutes) << " min\n";
  }
  if (!report.diagnostics.empty()) {
    std::cout << "Diagnostics (" << report.diagnostics.size() << "):\n";
    for (const auto& d : report.diagnostics) {
      std::cout << "  ["
                << nexussim::power::powerDiagnosticSeverityToString(d.severity) << "] "
                << d.code << ": " << d.message << "\n";
    }
  }
  return 0;
}

// ── validate-all aggregator ───────────────────────────────────────────────────
//
// Runs every validating engine against the project, converts each engine's
// private diagnostic type to nexussim::diagnostics::Diagnostic via
// DiagnosticConverters.hpp, feeds DiagnosticsEngine, and persists the result
// to simulation/diagnostics.json.  This is the single command the Problems
// Panel should call to get a unified, severity-sorted diagnostic feed.

int cmdValidateAll(const std::string& projectPath,
                   const std::string& registryPath,
                   bool jsonMode) {
  using namespace nexussim::diagnostics;

  // ── Load shared registry ─────────────────────────────────────────────────
  nexussim::registry::ComponentRegistryEngine registry;
  {
    const std::string regPath = registryPath.empty()
        ? "registry/components/builtin-components.json"
        : registryPath;
    registry.loadFromDirectory(regPath);
    registry.loadProjectComponents(projectPath);
  }

  DiagnosticsEngine diags;

  // ── ElectricalEngine ─────────────────────────────────────────────────────
  {
    nexussim::electrical::ElectricalEngine engine(&registry);
    if (engine.loadProject(projectPath).success) {
      for (const auto& d : engine.validate().diagnostics)
        diags.addDiagnostic(toCanonical(d));
    }
  }

  // ── PowerEngine ───────────────────────────────────────────────────────────
  {
    nexussim::power::PowerEngine engine(&registry);
    if (engine.loadProject(projectPath).success) {
      for (const auto& d : engine.validate().diagnostics)
        diags.addDiagnostic(toCanonical(d));
    }
  }

  // ── PhysicalLayoutEngine — already returns canonical Diagnostic ───────────
  {
    nexussim::physical::PhysicalLayoutEngine engine;
    // PhysicalLayoutEngine is in-memory only; populate from project JSON if
    // a load API exists in a future iteration.  For now validate current state.
    for (const auto& d : engine.validate())
      diags.addDiagnostic(d);
  }

  // ── NetworkEngine ─────────────────────────────────────────────────────────
  {
    nexussim::network::NetworkEngine engine;
    if (engine.loadProject(projectPath).success) {
      for (const auto& d : engine.validate().diagnostics)
        diags.addDiagnostic(toCanonical(d));
    }
  }

  // ── FirmwareEngine ────────────────────────────────────────────────────────
  {
    nexussim::firmware::FirmwareEngine engine;
    if (engine.loadProject(projectPath).success) {
      for (const auto& d : engine.validateBindings().diagnostics)
        diags.addDiagnostic(toCanonical(d));
    }
  }

  // ── PluginEngine ──────────────────────────────────────────────────────────
  {
    nexussim::plugin::PluginEngine engine;
    if (engine.loadProject(projectPath).success) {
      for (const auto& d : engine.validateEnabledPlugins().diagnostics)
        diags.addDiagnostic(toCanonical(d));
    }
  }

  // ── Persist ───────────────────────────────────────────────────────────────
  const auto saveResult = diags.save(projectPath);
  if (!saveResult.success && !jsonMode) {
    std::cerr << "Warning: could not persist diagnostics ["
              << saveResult.errorCode << "]: " << saveResult.errorMessage << "\n";
  }

  // ── Report ────────────────────────────────────────────────────────────────
  const auto summary = diags.summarize();
  const bool hasErrors = summary.hasBlockers;

  if (jsonMode) {
    std::string data = "{\"total\":" + std::to_string(summary.total)
        + ",\"fatal\":"   + std::to_string(summary.fatal)
        + ",\"errors\":"  + std::to_string(summary.errors)
        + ",\"warnings\":" + std::to_string(summary.warnings)
        + ",\"infos\":"   + std::to_string(summary.infos)
        + ",\"hints\":"   + std::to_string(summary.hints)
        + ",\"savedPath\":\"" + jsonEscape(saveResult.savedPath.string()) + "\""
        + "}";
    printJsonResult(!hasErrors, "validate-all", data);
    return hasErrors ? 1 : 0;
  }

  std::cout << "validate-all: " << projectPath << "\n";
  if (diags.count() == 0) {
    std::cout << "No diagnostics found across all engines.\n";
    return 0;
  }

  for (const auto& d : diags.listAll()) {
    std::cout << "  [" << diagnosticSeverityToString(d.severity) << "] "
              << "[" << d.sourceEngine << "] "
              << d.message << "\n";
    if (!d.reason.empty())      std::cout << "    Reason: " << d.reason << "\n";
    if (!d.suggestedFix.empty()) std::cout << "    Fix:    " << d.suggestedFix << "\n";
  }

  std::cout << "\nSummary: "
            << summary.total    << " total, "
            << summary.fatal    << " fatal, "
            << summary.errors   << " errors, "
            << summary.warnings << " warnings, "
            << summary.infos    << " info, "
            << summary.hints    << " hints\n";
  if (saveResult.success)
    std::cout << "Saved: " << saveResult.savedPath.string() << "\n";

  return hasErrors ? 1 : 0;
}

// ── Diagnostics commands ──────────────────────────────────────────────────────

int cmdDiagnostics(const std::string& projectPath) {
  nexussim::diagnostics::DiagnosticsEngine engine;
  const auto lr = engine.loadProject(projectPath);
  if (!lr.success) {
    std::cerr << "Error [" << lr.errorCode << "]: " << lr.errorMessage << "\n";
    return 1;
  }
  if (engine.count() == 0) {
    std::cout << "No diagnostics saved for project: " << projectPath << "\n";
    return 0;
  }
  const auto sorted = engine.listAll();
  std::cout << "Diagnostics (" << sorted.size() << "):\n";
  for (const auto& d : sorted) {
    std::cout << "  ["
              << nexussim::diagnostics::diagnosticSeverityToString(d.severity) << "] "
              << d.ruleId << ": " << d.message << "\n";
    if (!d.sourceEngine.empty()) {
      std::cout << "    Source: " << d.sourceEngine << "\n";
    }
    if (!d.reason.empty()) {
      std::cout << "    Reason: " << d.reason << "\n";
    }
    if (!d.suggestedFix.empty()) {
      std::cout << "    Fix:    " << d.suggestedFix << "\n";
    }
  }
  const bool hasErrors = engine.hasErrors();
  return hasErrors ? 1 : 0;
}

int cmdDiagnosticsSummary(const std::string& projectPath, bool jsonMode) {
  nexussim::diagnostics::DiagnosticsEngine engine;
  const auto lr = engine.loadProject(projectPath);
  if (!lr.success) {
    if (jsonMode) {
      printJsonResult(false, "diagnostics-summary", "null",
                      {{lr.errorCode, lr.errorMessage}});
    } else {
      std::cerr << "Error [" << lr.errorCode << "]: " << lr.errorMessage << "\n";
    }
    return 1;
  }
  const auto s = engine.summarize();
  if (jsonMode) {
    const std::string data =
        "{\"total\":"    + std::to_string(s.total)    +
        ",\"fatal\":"    + std::to_string(s.fatal)    +
        ",\"errors\":"   + std::to_string(s.errors)   +
        ",\"warnings\":" + std::to_string(s.warnings) +
        ",\"infos\":"    + std::to_string(s.infos)    +
        ",\"hints\":"    + std::to_string(s.hints)    +
        ",\"hasBlockers\":" + (s.hasBlockers ? "true" : "false") + "}";
    printJsonResult(true, "diagnostics-summary", data);
    return 0;
  }
  std::cout << "Diagnostics summary: " << projectPath << "\n"
            << "  Total:    " << s.total    << "\n"
            << "  Fatal:    " << s.fatal    << "\n"
            << "  Errors:   " << s.errors   << "\n"
            << "  Warnings: " << s.warnings << "\n"
            << "  Info:     " << s.infos    << "\n"
            << "  Hints:    " << s.hints    << "\n"
            << "  Blockers: " << (s.hasBlockers ? "yes" : "no") << "\n";
  return 0;
}

int cmdClearDiagnostics(const std::string& projectPath) {
  nexussim::diagnostics::DiagnosticsEngine engine;
  const auto lr = engine.loadProject(projectPath);
  if (!lr.success) {
    std::cerr << "Error [" << lr.errorCode << "]: " << lr.errorMessage << "\n";
    return 1;
  }
  const auto before = engine.count();
  engine.clear();
  const auto sr = engine.save(projectPath);
  if (!sr.success) {
    std::cerr << "Error [" << sr.errorCode << "]: " << sr.errorMessage << "\n";
    return 1;
  }
  std::cout << "Cleared " << before << " diagnostic(s): " << projectPath << "\n";
  return 0;
}

// ── Firmware commands ─────────────────────────────────────────────────────────

int cmdDetectFirmware(const std::string& projectPath) {
  nexussim::firmware::FirmwareEngine engine;
  const auto lr = engine.loadProject(projectPath);
  if (!lr.success) {
    std::cerr << "Error [" << lr.errorCode << "]: " << lr.errorMessage << "\n";
    return 1;
  }

  const auto dr = engine.detectFirmwareProjects();
  if (dr.discovered.empty()) {
    std::cout << "No firmware projects found under: " << projectPath << "/firmware/\n";
  } else {
    std::cout << "Discovered firmware projects (" << dr.discovered.size() << "):\n";
    for (const auto& p : dr.discovered) {
      std::cout << "  " << p.projectPath.filename().string()
                << "  framework=" << nexussim::firmware::firmwareFrameworkToString(p.framework);
      if (!p.detectedBoard.empty()) {
        std::cout << "  board=" << p.detectedBoard;
      }
      if (!p.sketchName.empty()) {
        std::cout << "  sketch=" << p.sketchName;
      }
      std::cout << "\n";
    }
  }

  for (const auto& d : dr.diagnostics) {
    std::cout << "  ["
              << nexussim::firmware::firmwareDiagSeverityToString(d.severity)
              << "] " << d.code << ": " << d.message << "\n";
    if (!d.suggestedFix.empty()) {
      std::cout << "    Fix: " << d.suggestedFix << "\n";
    }
  }
  return 0;
}

int cmdFirmwareTargets(const std::string& projectPath) {
  nexussim::firmware::FirmwareEngine engine;
  const auto lr = engine.loadProject(projectPath);
  if (!lr.success) {
    std::cerr << "Error [" << lr.errorCode << "]: " << lr.errorMessage << "\n";
    return 1;
  }

  const auto targets = engine.listTargets();
  if (targets.empty()) {
    std::cout << "No firmware targets configured for: " << projectPath << "\n";
    return 0;
  }

  std::cout << "Firmware targets (" << targets.size() << "):\n";
  for (const auto& t : targets) {
    std::cout << "  " << t.targetId
              << "  instance=" << t.instanceId
              << "  framework=" << nexussim::firmware::firmwareFrameworkToString(t.framework)
              << "  board=" << t.board << "\n"
              << "    path=" << t.projectPath.string() << "\n";
    if (!t.buildArtifact.empty()) {
      std::cout << "    artifact=" << t.buildArtifact.string() << "\n";
    }
  }

  const auto vr = engine.validateBindings();
  if (!vr.diagnostics.empty()) {
    std::cout << "Binding diagnostics (" << vr.diagnostics.size() << "):\n";
    for (const auto& d : vr.diagnostics) {
      std::cout << "  [" << nexussim::firmware::firmwareDiagSeverityToString(d.severity)
                << "] " << d.code << ": " << d.message << "\n";
      if (!d.reason.empty()) {
        std::cout << "    Reason: " << d.reason << "\n";
      }
      if (!d.suggestedFix.empty()) {
        std::cout << "    Fix:    " << d.suggestedFix << "\n";
      }
    }
  }
  return 0;
}

int cmdBuildFirmware(const std::string& projectPath, const std::string& targetId) {
  nexussim::firmware::FirmwareEngine engine;
  const auto lr = engine.loadProject(projectPath);
  if (!lr.success) {
    std::cerr << "Error [" << lr.errorCode << "]: " << lr.errorMessage << "\n";
    return 1;
  }

  // Show the build plan first so the user can see what will run.
  const auto plan = engine.createBuildPlan(targetId);
  if (!plan.success) {
    std::cerr << "Error [" << plan.errorCode << "]: " << plan.errorMessage << "\n";
    return 1;
  }
  std::cout << "Build plan for target '" << targetId << "':\n"
            << "  tool: " << plan.command.tool << "\n"
            << "  args:";
  for (const auto& a : plan.command.args) {
    std::cout << " " << a;
  }
  std::cout << "\n  cwd:  " << plan.command.workingDir.string() << "\n";

  const auto result = engine.buildTarget(targetId);
  if (!result.output.empty()) {
    std::cout << "Build output:\n" << result.output;
  }

  if (!result.success) {
    std::cerr << "Build failed [" << result.errorCode << "]: "
              << result.errorMessage << "\n";
    for (const auto& d : result.diagnostics) {
      std::cerr << "  [" << nexussim::firmware::firmwareDiagSeverityToString(d.severity)
                << "] " << d.message << "\n";
      if (!d.suggestedFix.empty()) {
        std::cerr << "    Fix: " << d.suggestedFix << "\n";
      }
    }
    return 1;
  }

  std::cout << "Build succeeded for target '" << targetId << "'.\n";
  if (result.artifactPath.has_value()) {
    std::cout << "Artifact: " << result.artifactPath->string() << "\n";
  }
  return 0;
}

// ── Simulation runtime commands ───────────────────────────────────────────────

void printRuntimeSnapshot(const nexussim::simulation::RuntimeStateSnapshot& snap) {
    std::cout << "Runtime state:  " << nexussim::simulation::runtimeStateToString(snap.state) << "\n"
              << "Current tick:   " << snap.currentTick << "\n"
              << "Elapsed ms:     " << snap.elapsedMs   << "\n"
              << "Components (" << snap.components.size() << "):\n";
    for (const auto& c : snap.components) {
        std::cout << "  " << c.instanceId
                  << "  model=" << nexussim::simulation::simulationModelToString(c.simulationModel)
                  << "  supported=" << (c.supported ? "yes" : "no") << "\n";
        if (c.led.has_value()) {
            std::cout << "    led.on=" << (c.led->on ? "true" : "false")
                      << "  brightness=" << c.led->brightness << "\n";
        }
        if (c.button.has_value()) {
            std::cout << "    button.pressed=" << (c.button->pressed ? "true" : "false") << "\n";
        }
        if (c.servo.has_value()) {
            std::cout << "    servo.targetAngleDeg=" << c.servo->targetAngleDeg << "\n";
        }
        if (c.dcMotor.has_value()) {
            std::cout << "    dcmotor.running=" << (c.dcMotor->running ? "true" : "false")
                      << "  speed=" << c.dcMotor->speed << "\n";
        }
        if (c.ultrasonic.has_value()) {
            std::cout << "    ultrasonic.distanceCm=" << c.ultrasonic->distanceCm << "\n";
        }
    }
    if (!snap.diagnostics.empty()) {
        std::cout << "Diagnostics (" << snap.diagnostics.size() << "):\n";
        for (const auto& d : snap.diagnostics) {
            std::cout << "  ["
                      << nexussim::simulation::runtimeDiagSeverityToString(d.severity)
                      << "] " << d.code << ": " << d.message << "\n";
            if (!d.suggestedFix.empty()) {
                std::cout << "    Fix: " << d.suggestedFix << "\n";
            }
        }
    }
    if (!snap.recentEvents.empty()) {
        std::cout << "Recent events (" << snap.recentEvents.size() << "):\n";
        for (const auto& e : snap.recentEvents) {
            std::cout << "  [tick=" << e.tick << "] " << e.detail << "\n";
        }
    }
}

int cmdRuntimeStart(const std::string& projectPath) {
    nexussim::simulation::SimulationRuntime rt;
    const auto lr = rt.loadProject(projectPath);
    if (!lr.success) {
        std::cerr << "Error [" << lr.errorCode << "]: " << lr.errorMessage << "\n";
        return 1;
    }
    for (const auto& d : lr.diagnostics) {
        const bool isErr = (d.severity == nexussim::simulation::RuntimeDiagnosticSeverity::Error);
        (isErr ? std::cerr : std::cout)
            << "  [" << nexussim::simulation::runtimeDiagSeverityToString(d.severity)
            << "] " << d.code << ": " << d.message << "\n";
    }
    const auto sr = rt.start();
    if (!sr.success) {
        std::cerr << "Error [" << sr.errorCode << "]: " << sr.errorMessage << "\n";
        return 1;
    }
    std::cout << "Runtime started: " << projectPath << "\n";
    printRuntimeSnapshot(rt.snapshot());
    return 0;
}

int cmdRuntimeSnapshot(const std::string& projectPath, bool jsonMode) {
    nexussim::simulation::SimulationRuntime rt;
    const auto lr = rt.loadProject(projectPath);

    if (jsonMode) {
        if (!lr.success) {
            printJsonResult(false, "runtime-snapshot", "null",
                            {{lr.errorCode, lr.errorMessage}});
            return 1;
        }
        const std::string data = runtimeSnapshotToJson(projectPath, rt.snapshot());
        printJsonResult(true, "runtime-snapshot", data);
        return 0;
    }

    if (!lr.success) {
        std::cerr << "Error [" << lr.errorCode << "]: " << lr.errorMessage << "\n";
        return 1;
    }
    std::cout << "Runtime snapshot: " << projectPath << "\n";
    printRuntimeSnapshot(rt.snapshot());
    return 0;
}

int cmdRuntimeTick(const std::string& projectPath, const std::string& msStr) {
    int ms = 0;
    try {
        ms = std::stoi(msStr);
    } catch (...) {
        std::cerr << "Error: <ms> must be a positive integer, got: " << msStr << "\n";
        return 1;
    }
    if (ms <= 0) {
        std::cerr << "Error: <ms> must be positive.\n";
        return 1;
    }

    nexussim::simulation::SimulationRuntime rt;
    const auto lr = rt.loadProject(projectPath);
    if (!lr.success) {
        std::cerr << "Error [" << lr.errorCode << "]: " << lr.errorMessage << "\n";
        return 1;
    }
    if (const auto sr = rt.start(); !sr.success) {
        std::cerr << "Error [" << sr.errorCode << "]: " << sr.errorMessage << "\n";
        return 1;
    }
    const auto tr = rt.tickFor(std::chrono::milliseconds(ms));
    if (!tr.success) {
        std::cerr << "Error [" << tr.errorCode << "]: " << tr.errorMessage << "\n";
        return 1;
    }
    std::cout << "Runtime ticked " << tr.ticksAdvanced << " tick(s) over " << ms << " ms: "
              << projectPath << "\n";
    printRuntimeSnapshot(rt.snapshot());
    return 0;
}

// ── Network engine commands ───────────────────────────────────────────────────

int cmdValidateNetwork(const std::string& projectPath) {
    nexussim::network::NetworkEngine engine;
    const auto lr = engine.loadProject(projectPath);
    if (!lr.success) {
        std::cerr << "Error [" << lr.errorCode << "]: " << lr.errorMessage << "\n";
        return 1;
    }
    for (const auto& d : lr.diagnostics) {
        std::cerr << "  ["
                  << nexussim::network::networkDiagSeverityToString(d.severity)
                  << "] " << d.code << ": " << d.message << "\n";
    }

    const auto vr = engine.validate();
    if (vr.diagnostics.empty()) {
        std::cout << "No network issues found: " << projectPath << "\n";
        return 0;
    }

    bool hasErrors = false;
    std::cout << "Network diagnostics (" << vr.diagnostics.size() << "):\n";
    for (const auto& d : vr.diagnostics) {
        if (d.severity == nexussim::network::NetworkDiagnosticSeverity::Error) {
            hasErrors = true;
        }
        std::cout << "  [" << nexussim::network::networkDiagSeverityToString(d.severity)
                  << "] " << d.code << ": " << d.message << "\n";
        if (!d.reason.empty()) {
            std::cout << "    Reason: " << d.reason << "\n";
        }
        if (!d.suggestedFix.empty()) {
            std::cout << "    Fix:    " << d.suggestedFix << "\n";
        }
    }
    return hasErrors ? 1 : 0;
}

int cmdNetworkTopology(const std::string& projectPath, bool jsonMode) {
    nexussim::network::NetworkEngine engine;
    const auto lr = engine.loadProject(projectPath);

    if (jsonMode) {
        if (!lr.success) {
            printJsonResult(false, "network-topology", "null",
                            {{lr.errorCode, lr.errorMessage}});
            return 1;
        }
        const auto networks = engine.listNetworks();
        const auto nodes    = engine.listNodes();
        const auto vr       = engine.validate();

        std::string data = "{";
        data += "\"projectPath\":\"" + jsonEscape(projectPath) + "\"";

        // networks
        data += ",\"networks\":[";
        for (std::size_t i = 0; i < networks.size(); ++i) {
            const auto& n = networks[i];
            data += "{\"networkId\":\"" + jsonEscape(n.networkId) + "\"";
            data += ",\"type\":\""      + std::string(nexussim::network::networkInterfaceTypeToString(n.type)) + "\"";
            data += ",\"cidr\":\""      + jsonEscape(n.cidr)    + "\"";
            data += ",\"gateway\":\""   + jsonEscape(n.gateway) + "\"}";
            if (i + 1 < networks.size()) data += ",";
        }
        data += "]";

        // nodes
        data += ",\"nodes\":[";
        for (std::size_t i = 0; i < nodes.size(); ++i) {
            const auto& nd = nodes[i];
            data += "{\"instanceId\":\"" + jsonEscape(nd.instanceId) + "\"";
            data += ",\"role\":\""        + std::string(nexussim::network::networkNodeRoleToString(nd.role)) + "\"";
            data += ",\"interfaces\":[";
            for (std::size_t j = 0; j < nd.interfaces.size(); ++j) {
                const auto& iface = nd.interfaces[j];
                data += "{\"name\":\""      + jsonEscape(iface.name)      + "\"";
                data += ",\"networkId\":\"" + jsonEscape(iface.networkId) + "\"";
                data += ",\"ip\":\""        + jsonEscape(iface.ip)        + "\"}";
                if (j + 1 < nd.interfaces.size()) data += ",";
            }
            data += "]}";
            if (i + 1 < nodes.size()) data += ",";
        }
        data += "]";

        // validation
        data += ",\"validation\":{";
        data += "\"valid\":" + std::string(vr.valid ? "true" : "false");
        data += ",\"diagnostics\":[";
        for (std::size_t i = 0; i < vr.diagnostics.size(); ++i) {
            const auto& d = vr.diagnostics[i];
            data += "{\"severity\":\"" + std::string(nexussim::network::networkDiagSeverityToString(d.severity)) + "\"";
            data += ",\"sourceEngine\":\"NetworkEngine\"";
            data += ",\"code\":\""    + jsonEscape(d.code)    + "\"";
            data += ",\"message\":\"" + jsonEscape(d.message) + "\"";
            if (!d.reason.empty())      data += ",\"reason\":\""       + jsonEscape(d.reason)      + "\"";
            if (!d.suggestedFix.empty()) data += ",\"suggestedFix\":\"" + jsonEscape(d.suggestedFix) + "\"";
            data += "}";
            if (i + 1 < vr.diagnostics.size()) data += ",";
        }
        data += "]}";

        data += "}";
        printJsonResult(true, "network-topology", data);
        return 0;
    }

    if (!lr.success) {
        std::cerr << "Error [" << lr.errorCode << "]: " << lr.errorMessage << "\n";
        return 1;
    }

    const auto networks = engine.listNetworks();
    std::cout << "Networks (" << networks.size() << "):\n";
    for (const auto& n : networks) {
        std::cout << "  " << n.networkId
                  << "  type=" << nexussim::network::networkInterfaceTypeToString(n.type)
                  << "  cidr=" << n.cidr
                  << "  gateway=" << n.gateway << "\n";
    }

    const auto nodes = engine.listNodes();
    std::cout << "Nodes (" << nodes.size() << "):\n";
    for (const auto& nd : nodes) {
        std::cout << "  " << nd.instanceId
                  << "  role=" << nexussim::network::networkNodeRoleToString(nd.role)
                  << "  interfaces=" << nd.interfaces.size() << "\n";
        for (const auto& iface : nd.interfaces) {
            std::cout << "    " << iface.name
                      << "  network=" << iface.networkId
                      << "  ip=" << iface.ip << "\n";
        }
    }
    return 0;
}

int cmdNetworkPath(const std::string& projectPath,
                   const std::string& fromId,
                   const std::string& toId) {
    nexussim::network::NetworkEngine engine;
    const auto lr = engine.loadProject(projectPath);
    if (!lr.success) {
        std::cerr << "Error [" << lr.errorCode << "]: " << lr.errorMessage << "\n";
        return 1;
    }

    const auto pr = engine.resolvePath(fromId, toId);
    if (!pr.success) {
        std::cerr << "Error [" << pr.errorCode << "]: " << pr.errorMessage << "\n";
        return 1;
    }

    if (pr.path.reachable) {
        std::cout << "Path: " << fromId << " → " << toId << "\n"
                  << "  Reachable:         yes\n"
                  << "  Hops:              " << pr.path.hops.size() << "\n"
                  << "  Estimated latency: " << pr.path.estimatedLatencyMs << " ms\n"
                  << "  Route:";
        for (const auto& hop : pr.path.hops) {
            std::cout << " " << hop;
        }
        std::cout << "\n";
        return 0;
    } else {
        std::cout << "Path: " << fromId << " → " << toId << "\n"
                  << "  Reachable: no\n";
        return 1;
    }
}

// ── Plugin engine commands ────────────────────────────────────────────────────

int cmdListPlugins(const std::string& projectPath, bool jsonMode) {
    nexussim::plugin::PluginEngine engine;
    const auto lr = engine.loadProject(projectPath);
    if (!lr.success) {
        if (jsonMode) {
            printJsonResult(false, "list-plugins", "{}",
                            {{"LOAD_FAILED", lr.errorMessage}});
            return 1;
        }
        std::cerr << "Error [" << lr.errorCode << "]: " << lr.errorMessage << "\n";
        return 1;
    }

    const auto enabled    = engine.listEnabledPlugins();
    const auto discovered = engine.listDiscoveredPlugins();

    if (jsonMode) {
        std::string pluginsArr = "[";
        for (std::size_t i = 0; i < enabled.size(); ++i) {
            const auto& ep = enabled[i];
            if (i) pluginsArr += ",";
            pluginsArr += "{\"pluginId\":\""  + jsonEscape(ep.pluginId)  + "\""
                           ",\"enabled\":"    + (ep.enabled ? "true" : "false") +
                           ",\"localPath\":\"" + jsonEscape(ep.localPath) + "\"";
            for (const auto& m : discovered) {
                if (m.pluginId == ep.pluginId) {
                    pluginsArr += ",\"displayName\":\"" + jsonEscape(m.displayName) + "\""
                                   ",\"version\":\""    + jsonEscape(m.version)     + "\""
                                   ",\"publisher\":\""  + jsonEscape(m.publisher)   + "\"";
                    break;
                }
            }
            pluginsArr += "}";
        }
        pluginsArr += "]";

        std::string diagsArr = "[";
        for (std::size_t i = 0; i < lr.diagnostics.size(); ++i) {
            const auto& d = lr.diagnostics[i];
            if (i) diagsArr += ",";
            diagsArr += "{\"severity\":\"" + std::string(nexussim::plugin::pluginDiagSeverityToString(d.severity)) + "\""
                         ",\"code\":\""    + jsonEscape(d.code)    + "\""
                         ",\"message\":\"" + jsonEscape(d.message) + "\"";
            if (!d.reason.empty())      diagsArr += ",\"reason\":\""       + jsonEscape(d.reason)      + "\"";
            if (!d.suggestedFix.empty()) diagsArr += ",\"suggestedFix\":\"" + jsonEscape(d.suggestedFix) + "\"";
            diagsArr += "}";
        }
        diagsArr += "]";

        printJsonResult(true, "list-plugins",
                        "{\"plugins\":" + pluginsArr + ",\"diagnostics\":" + diagsArr + "}");
        return 0;
    }

    for (const auto& d : lr.diagnostics) {
        std::cerr << "  ["
                  << nexussim::plugin::pluginDiagSeverityToString(d.severity)
                  << "] " << d.code << ": " << d.message << "\n";
    }
    if (enabled.empty()) {
        std::cout << "No plugins configured for: " << projectPath << "\n";
        return 0;
    }
    std::cout << "Plugins (" << enabled.size() << "):\n";
    for (const auto& ep : enabled) {
        std::cout << "  " << ep.pluginId
                  << "  enabled=" << (ep.enabled ? "yes" : "no")
                  << "  path=" << ep.localPath << "\n";
        for (const auto& m : discovered) {
            if (m.pluginId == ep.pluginId) {
                std::cout << "    displayName=" << m.displayName
                          << "  version=" << m.version
                          << "  publisher=" << m.publisher << "\n";
                if (!m.contributes.components.empty()) {
                    std::cout << "    components: "
                              << m.contributes.components.size() << " file(s)\n";
                }
                break;
            }
        }
    }
    return 0;
}

int cmdDiscoverPlugins(const std::string& pluginDir) {
    nexussim::plugin::PluginEngine engine;
    const auto dr = engine.discoverPlugins(pluginDir);
    if (!dr.success) {
        std::cerr << "Error [" << dr.errorCode << "]: " << dr.errorMessage << "\n";
        return 1;
    }
    if (dr.discovered.empty()) {
        std::cout << "No plugins found in: " << pluginDir << "\n";
    } else {
        std::cout << "Discovered plugins (" << dr.discovered.size() << "):\n";
        for (const auto& m : dr.discovered) {
            std::cout << "  " << m.pluginId
                      << "  version=" << m.version
                      << "  displayName=" << m.displayName << "\n";
            if (!m.compatibility.minVersion.empty()) {
                std::cout << "    compat: "
                          << m.compatibility.minVersion << " – "
                          << m.compatibility.maxVersion << "\n";
            }
            if (!m.contributes.components.empty()) {
                std::cout << "    components: "
                          << m.contributes.components.size() << " file(s)\n";
            }
        }
    }
    for (const auto& d : dr.diagnostics) {
        std::cerr << "  ["
                  << nexussim::plugin::pluginDiagSeverityToString(d.severity)
                  << "] " << d.code << ": " << d.message << "\n";
    }
    return dr.diagnostics.empty() ? 0 : 1;
}

int cmdValidatePlugins(const std::string& projectPath) {
    nexussim::plugin::PluginEngine engine;
    const auto lr = engine.loadProject(projectPath);
    if (!lr.success) {
        std::cerr << "Error [" << lr.errorCode << "]: " << lr.errorMessage << "\n";
        return 1;
    }

    const auto vr = engine.validateEnabledPlugins();
    if (vr.diagnostics.empty()) {
        std::cout << "No plugin issues found: " << projectPath << "\n";
        return 0;
    }

    bool hasErrors = false;
    std::cout << "Plugin diagnostics (" << vr.diagnostics.size() << "):\n";
    for (const auto& d : vr.diagnostics) {
        if (d.severity == nexussim::plugin::PluginDiagnosticSeverity::Error) {
            hasErrors = true;
        }
        std::cout << "  ["
                  << nexussim::plugin::pluginDiagSeverityToString(d.severity)
                  << "] " << d.code << ": " << d.message << "\n";
        if (!d.reason.empty()) {
            std::cout << "    Reason: " << d.reason << "\n";
        }
        if (!d.suggestedFix.empty()) {
            std::cout << "    Fix:    " << d.suggestedFix << "\n";
        }
    }
    return hasErrors ? 1 : 0;
}

// ── MCP engine commands ───────────────────────────────────────────────────────

int cmdMcpListTools(const std::string& projectPath, bool jsonMode) {
    nexussim::mcp::McpServerEngine engine;
    const auto lr = engine.loadProject(projectPath);
    if (!lr.success) {
        if (jsonMode) {
            printJsonResult(false, "mcp-list-tools", "{}",
                            {{"LOAD_FAILED", lr.errorMessage}});
            return 1;
        }
        std::cerr << "Error [" << lr.errorCode << "]: " << lr.errorMessage << "\n";
        return 1;
    }
    const auto tools = engine.listTools();
    if (jsonMode) {
        std::string arr = "[";
        for (std::size_t i = 0; i < tools.size(); ++i) {
            const auto& t = tools[i];
            if (i) arr += ",";
            arr += "{\"name\":\""        + jsonEscape(t.name)        + "\""
                    ",\"description\":\"" + jsonEscape(t.description) + "\"}";
        }
        arr += "]";
        printJsonResult(true, "mcp-list-tools", "{\"tools\":" + arr + "}");
        return 0;
    }
    std::cout << "MCP tools (" << tools.size() << ") for: " << projectPath << "\n";
    for (const auto& t : tools) {
        std::cout << "  " << t.name << "\n"
                  << "    " << t.description << "\n";
    }
    return 0;
}

int cmdMcpListResources(const std::string& projectPath) {
    nexussim::mcp::McpServerEngine engine;
    const auto lr = engine.loadProject(projectPath);
    if (!lr.success) {
        std::cerr << "Error [" << lr.errorCode << "]: " << lr.errorMessage << "\n";
        return 1;
    }
    const auto resources = engine.listResources();
    std::cout << "MCP resources (" << resources.size() << ") for: " << projectPath << "\n";
    for (const auto& r : resources) {
        std::cout << "  " << r.uri << "\n"
                  << "    " << r.description << "\n";
    }
    return 0;
}

int cmdMcpCall(const std::string& projectPath,
               const std::string& toolName,
               const std::string& inputJson) {
    nexussim::mcp::McpServerEngine engine;
    const auto lr = engine.loadProject(projectPath);
    if (!lr.success) {
        std::cerr << "Error [" << lr.errorCode << "]: " << lr.errorMessage << "\n";
        return 1;
    }

    nexussim::mcp::McpToolCall call;
    call.name      = toolName;
    call.inputJson = inputJson;

    const auto result = engine.callTool(call);
    if (!result.success) {
        std::cerr << "Error [" << result.errorCode << "]: " << result.errorMessage << "\n";
        return 1;
    }
    std::cout << result.content << "\n";
    return 0;
}

int cmdMcpReadResource(const std::string& projectPath, const std::string& uri) {
    nexussim::mcp::McpServerEngine engine;
    const auto lr = engine.loadProject(projectPath);
    if (!lr.success) {
        std::cerr << "Error [" << lr.errorCode << "]: " << lr.errorMessage << "\n";
        return 1;
    }

    const auto result = engine.readResource({uri});
    if (!result.success) {
        std::cerr << "Error [" << result.errorCode << "]: " << result.errorMessage << "\n";
        return 1;
    }
    std::cout << result.content << "\n";
    return 0;
}

// ── Import/export commands ────────────────────────────────────────────────────

int cmdExportProject(const std::string& projectPath, const std::string& archivePath) {
    nexussim::importexport::ImportExportEngine engine;
    nexussim::importexport::ExportProjectRequest req;
    req.sourceProjectPath = projectPath;
    req.targetPath        = archivePath;

    const auto result = engine.exportProjectArchive(req);
    if (!result.success) {
        std::cerr << "Error [" << result.errorCode << "]: " << result.errorMessage << "\n";
        return 1;
    }
    std::cout << "Project exported: " << result.outputPath.string() << "\n"
              << "  Files copied: " << result.filesCopied << "\n";
    for (const auto& w : result.warnings) {
        std::cerr << "  [warn] " << w << "\n";
    }
    return 0;
}

int cmdImportProject(const std::string& archivePath,
                     const std::string& targetParentDir) {
    nexussim::importexport::ImportExportEngine engine;
    nexussim::importexport::ImportProjectRequest req;
    req.archivePath     = archivePath;
    req.targetParentDir = targetParentDir;

    const auto result = engine.importProjectArchive(req);
    if (!result.success) {
        std::cerr << "Error [" << result.errorCode << "]: " << result.errorMessage << "\n";
        return 1;
    }
    std::cout << "Project imported: " << result.importedProjectPath.string() << "\n"
              << "  Files copied: " << result.filesCopied << "\n";
    for (const auto& w : result.warnings) {
        std::cerr << "  [warn] " << w << "\n";
    }
    return 0;
}

int cmdExportDiagnostics(const std::string& projectPath,
                          const std::string& outputJsonPath) {
    nexussim::importexport::ImportExportEngine engine;
    nexussim::importexport::ExportDiagnosticsRequest req;
    req.sourceProjectPath = projectPath;
    req.targetJsonPath    = outputJsonPath;

    const auto result = engine.exportDiagnosticsJson(req);
    if (!result.success) {
        std::cerr << "Error [" << result.errorCode << "]: " << result.errorMessage << "\n";
        return 1;
    }
    std::cout << "Diagnostics exported: " << result.outputPath.string() << "\n";
    return 0;
}

} // namespace

int main(int argc, char* argv[]) {
  const bool jsonMode = hasJsonFlag(argc, argv);

  if (argc > 1) {
    const std::string arg = argv[1];

    if (arg == "--health") {
      printHealth();
      return 0;
    }
    if (arg == "--engines") {
      printEngines();
      return 0;
    }
    if (arg == "--version") {
      printVersion();
      return 0;
    }
    if (arg == "--help" || arg == "-h") {
      printHelp();
      return 0;
    }
    if (arg == "create-project") {
      if (argc < 4) {
        std::cerr << "Usage: nexussim_daemon create-project <parent-dir> <name> [--json]\n";
        return 1;
      }
      return cmdCreateProject(argv[2], argv[3], jsonMode);
    }
    if (arg == "open-project") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon open-project <project-path> [--json]\n";
        return 1;
      }
      return cmdOpenProject(argv[2], jsonMode);
    }
    if (arg == "validate-project") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon validate-project <project-path> [--json]\n";
        return 1;
      }
      return cmdValidateProject(argv[2], jsonMode);
    }
    if (arg == "list-components") {
      const std::string reg = parseFlag(argc, argv, "--registry");
      return cmdListComponents(reg, jsonMode);
    }
    if (arg == "search-components") {
      return cmdSearchComponents(argc, argv);
    }
    if (arg == "show-component") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon show-component <id> [--registry <path>]\n";
        return 1;
      }
      const std::string reg = parseFlag(argc, argv, "--registry");
      return cmdShowComponent(argv[2], reg);
    }
    if (arg == "validate-components") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon validate-components <project-path> [--registry <path>]\n";
        return 1;
      }
      const std::string reg = parseFlag(argc, argv, "--registry");
      return cmdValidateComponents(argv[2], reg);
    }
    if (arg == "validate-electrical") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon validate-electrical <project-path> [--registry <path>] [--json]\n";
        return 1;
      }
      const std::string reg = parseFlag(argc, argv, "--registry");
      return cmdValidateElectrical(argv[2], reg, jsonMode);
    }
    if (arg == "list-electrical-components") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon list-electrical-components <project-path>\n";
        return 1;
      }
      return cmdListElectricalComponents(argv[2]);
    }
    if (arg == "list-nets") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon list-nets <project-path>\n";
        return 1;
      }
      return cmdListNets(argv[2]);
    }
    if (arg == "analyze-power") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon analyze-power <project-path> [--registry <path>]\n";
        return 1;
      }
      const std::string reg = parseFlag(argc, argv, "--registry");
      return cmdAnalyzePower(argv[2], reg);
    }
    if (arg == "validate-power") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon validate-power <project-path> [--registry <path>]\n";
        return 1;
      }
      const std::string reg = parseFlag(argc, argv, "--registry");
      return cmdValidatePower(argv[2], reg);
    }
    if (arg == "power-report") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon power-report <project-path> [--registry <path>]\n";
        return 1;
      }
      const std::string reg = parseFlag(argc, argv, "--registry");
      return cmdPowerReport(argv[2], reg);
    }
    if (arg == "validate-all") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon validate-all <project-path> [--registry <path>] [--json]\n";
        return 1;
      }
      const std::string reg = parseFlag(argc, argv, "--registry");
      return cmdValidateAll(argv[2], reg, jsonMode);
    }
    if (arg == "diagnostics") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon diagnostics <project-path>\n";
        return 1;
      }
      return cmdDiagnostics(argv[2]);
    }
    if (arg == "diagnostics-summary") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon diagnostics-summary <project-path> [--json]\n";
        return 1;
      }
      return cmdDiagnosticsSummary(argv[2], jsonMode);
    }
    if (arg == "clear-diagnostics") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon clear-diagnostics <project-path>\n";
        return 1;
      }
      return cmdClearDiagnostics(argv[2]);
    }
    if (arg == "detect-firmware") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon detect-firmware <project-path>\n";
        return 1;
      }
      return cmdDetectFirmware(argv[2]);
    }
    if (arg == "firmware-targets") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon firmware-targets <project-path>\n";
        return 1;
      }
      return cmdFirmwareTargets(argv[2]);
    }
    if (arg == "build-firmware") {
      if (argc < 4) {
        std::cerr << "Usage: nexussim_daemon build-firmware <project-path> <target-id>\n";
        return 1;
      }
      return cmdBuildFirmware(argv[2], argv[3]);
    }
    if (arg == "runtime-start") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon runtime-start <project-path>\n";
        return 1;
      }
      return cmdRuntimeStart(argv[2]);
    }
    if (arg == "runtime-snapshot") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon runtime-snapshot <project-path> [--json]\n";
        return 1;
      }
      return cmdRuntimeSnapshot(argv[2], jsonMode);
    }
    if (arg == "runtime-tick") {
      if (argc < 4) {
        std::cerr << "Usage: nexussim_daemon runtime-tick <project-path> <ms>\n";
        return 1;
      }
      return cmdRuntimeTick(argv[2], argv[3]);
    }
    if (arg == "validate-network") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon validate-network <project-path>\n";
        return 1;
      }
      return cmdValidateNetwork(argv[2]);
    }
    if (arg == "network-topology") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon network-topology <project-path> [--json]\n";
        return 1;
      }
      return cmdNetworkTopology(argv[2], jsonMode);
    }
    if (arg == "network-path") {
      if (argc < 5) {
        std::cerr << "Usage: nexussim_daemon network-path <project-path> <from-id> <to-id>\n";
        return 1;
      }
      return cmdNetworkPath(argv[2], argv[3], argv[4]);
    }
    if (arg == "list-plugins") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon list-plugins <project-path> [--json]\n";
        return 1;
      }
      return cmdListPlugins(argv[2], jsonMode);
    }
    if (arg == "discover-plugins") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon discover-plugins <plugin-directory>\n";
        return 1;
      }
      return cmdDiscoverPlugins(argv[2]);
    }
    if (arg == "validate-plugins") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon validate-plugins <project-path>\n";
        return 1;
      }
      return cmdValidatePlugins(argv[2]);
    }
    if (arg == "mcp-list-tools") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon mcp-list-tools <project-path> [--json]\n";
        return 1;
      }
      return cmdMcpListTools(argv[2], jsonMode);
    }
    if (arg == "mcp-list-resources") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon mcp-list-resources <project-path>\n";
        return 1;
      }
      return cmdMcpListResources(argv[2]);
    }
    if (arg == "mcp-call") {
      if (argc < 5) {
        std::cerr << "Usage: nexussim_daemon mcp-call <project-path> <tool-name> <json>\n";
        return 1;
      }
      return cmdMcpCall(argv[2], argv[3], argv[4]);
    }
    if (arg == "mcp-read-resource") {
      if (argc < 4) {
        std::cerr << "Usage: nexussim_daemon mcp-read-resource <project-path> <uri>\n";
        return 1;
      }
      return cmdMcpReadResource(argv[2], argv[3]);
    }
    if (arg == "export-project") {
      if (argc < 4) {
        std::cerr << "Usage: nexussim_daemon export-project <project-path> <archive-path>\n";
        return 1;
      }
      return cmdExportProject(argv[2], argv[3]);
    }
    if (arg == "import-project") {
      if (argc < 4) {
        std::cerr << "Usage: nexussim_daemon import-project <archive-path> <target-parent-dir>\n";
        return 1;
      }
      return cmdImportProject(argv[2], argv[3]);
    }
    if (arg == "export-diagnostics") {
      if (argc < 4) {
        std::cerr << "Usage: nexussim_daemon export-diagnostics <project-path> <output.json>\n";
        return 1;
      }
      return cmdExportDiagnostics(argv[2], argv[3]);
    }

    std::cerr << "Unknown option or command: " << arg << "\n";
    printHelp();
    return 1;
  }

  std::cout << "NexusSim Daemon " << nexussim::VERSION << "\n"
            << "Use --help for usage information\n";
  return 0;
}
