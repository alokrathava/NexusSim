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
      << "Commands:\n"
      << "  create-project <parent-dir> <name>   Create a new NexusSim project\n"
      << "  open-project   <project-path>        Open and verify a project\n"
      << "  validate-project <project-path>      Validate project structure\n";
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

  const nexussim::core::EngineStatus statuses[] = {
      projectEngine.status(),    graphEngine.status(),
      electricalEngine.status(), physicalEngine.status(),
      thermalEngine.status(),    simulationEngine.status(),
      diagnosticsEngine.status(),toolchainEngine.status(),
      inferenceEngine.status(),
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

    std::cerr << "Unknown option or command: " << arg << "\n";
    printHelp();
    return 1;
  }

  std::cout << "NexusSim Daemon " << nexussim::VERSION << "\n"
            << "Use --help for usage information\n";
  return 0;
}
