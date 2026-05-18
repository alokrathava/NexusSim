#include <filesystem>
#include <iostream>
#include <string>

#include <nexussim/version.hpp>

#include <nexussim/core/EngineStatus.hpp>
#include <nexussim/diagnostics/DiagnosticsEngine.hpp>
#include <nexussim/electrical/ElectricalPowerEngine.hpp>
#include <nexussim/graph/HardwareGraphEngine.hpp>
#include <nexussim/inference/CodeHardwareInferenceEngine.hpp>
#include <nexussim/physical/PhysicalLayoutEngine.hpp>
#include <nexussim/project/ProjectEngine.hpp>
#include <nexussim/registry/ComponentRegistryEngine.hpp>
#include <nexussim/simulation/SimulationRuntimeEngine.hpp>
#include <nexussim/thermal/ThermalCoolingEngine.hpp>
#include <nexussim/toolchain/ToolchainEngine.hpp>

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
  nexussim::electrical::ElectricalPowerEngine electricalEngine;
  nexussim::physical::PhysicalLayoutEngine    physicalEngine;
  nexussim::thermal::ThermalCoolingEngine     thermalEngine;
  nexussim::simulation::SimulationRuntimeEngine simulationEngine;
  nexussim::diagnostics::DiagnosticsEngine     diagnosticsEngine;
  nexussim::toolchain::ToolchainEngine         toolchainEngine;
  nexussim::inference::CodeHardwareInferenceEngine inferenceEngine;
  nexussim::registry::ComponentRegistryEngine  registryEngine;

  const nexussim::core::EngineStatus statuses[] = {
      projectEngine.status(),    graphEngine.status(),
      electricalEngine.status(), physicalEngine.status(),
      thermalEngine.status(),    simulationEngine.status(),
      diagnosticsEngine.status(),toolchainEngine.status(),
      inferenceEngine.status(),  registryEngine.status(),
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

// --- Project commands ---

int cmdCreateProject(const std::string& parentDir, const std::string& projectName) {
  nexussim::project::ProjectEngine engine;
  nexussim::project::CreateProjectRequest req;
  req.parentDirectory = parentDir;
  req.projectName     = projectName;

  const auto result = engine.createProject(req);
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

int cmdOpenProject(const std::string& projectPath) {
  nexussim::project::ProjectEngine engine;
  const auto result = engine.openProject(projectPath);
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

int cmdValidateProject(const std::string& projectPath) {
  nexussim::project::ProjectEngine engine;
  const auto result = engine.validateProject(projectPath);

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

int cmdListComponents(const std::string& registryPath) {
  const auto engine = loadRegistry(registryPath);
  const auto components = engine.listAllComponents();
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

} // namespace

int main(int argc, char* argv[]) {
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
        std::cerr << "Usage: nexussim_daemon create-project <parent-dir> <name>\n";
        return 1;
      }
      return cmdCreateProject(argv[2], argv[3]);
    }
    if (arg == "open-project") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon open-project <project-path>\n";
        return 1;
      }
      return cmdOpenProject(argv[2]);
    }
    if (arg == "validate-project") {
      if (argc < 3) {
        std::cerr << "Usage: nexussim_daemon validate-project <project-path>\n";
        return 1;
      }
      return cmdValidateProject(argv[2]);
    }
    if (arg == "list-components") {
      const std::string reg = parseFlag(argc, argv, "--registry");
      return cmdListComponents(reg);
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

    std::cerr << "Unknown option or command: " << arg << "\n";
    printHelp();
    return 1;
  }

  std::cout << "NexusSim Daemon " << nexussim::VERSION << "\n"
            << "Use --help for usage information\n";
  return 0;
}
