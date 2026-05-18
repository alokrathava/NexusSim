#include <nexussim/firmware/FirmwareEngine.hpp>

#include <nlohmann/json.hpp>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>

#if !defined(_WIN32)
#  include <sys/wait.h>
#endif

namespace nexussim::firmware {

namespace {

// ── JSON helpers ──────────────────────────────────────────────────────────────

std::optional<nlohmann::json> readJsonFile(const std::filesystem::path& path) {
    std::ifstream ifs(path);
    if (!ifs.is_open()) return std::nullopt;
    try {
        nlohmann::json j;
        ifs >> j;
        return j;
    } catch (...) {
        return std::nullopt;
    }
}

// ── Framework helpers ─────────────────────────────────────────────────────────

FirmwareFramework frameworkFromString(const std::string& s) noexcept {
    if (s == "platformio")     return FirmwareFramework::PlatformIO;
    if (s == "arduino-cli")    return FirmwareFramework::ArduinoCLI;
    if (s == "cmake-embedded") return FirmwareFramework::CMakeEmbedded;
    return FirmwareFramework::Unknown;
}

// ── Detection helpers ─────────────────────────────────────────────────────────

bool hasPlatformIoIni(const std::filesystem::path& dir) {
    std::error_code ec;
    return std::filesystem::exists(dir / "platformio.ini", ec);
}

bool hasInoFile(const std::filesystem::path& dir) {
    std::error_code ec;
    if (!std::filesystem::is_directory(dir, ec)) return false;
    for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
        if (entry.path().extension() == ".ino") return true;
    }
    return false;
}

bool hasCMakeEmbedded(const std::filesystem::path& dir) {
    std::error_code ec;
    if (!std::filesystem::exists(dir / "CMakeLists.txt", ec)) return false;
    std::ifstream f(dir / "CMakeLists.txt");
    if (!f.is_open()) return false;
    std::string line;
    while (std::getline(f, line)) {
        if (line.find("idf_component_register") != std::string::npos ||
            line.find("pico_sdk_init")          != std::string::npos ||
            line.find("nexussim-embedded")       != std::string::npos) {
            return true;
        }
    }
    return false;
}

// Parse the first "board = <name>" entry found in a platformio.ini.
std::string parsePioBoard(const std::filesystem::path& iniPath) {
    std::ifstream f(iniPath);
    if (!f.is_open()) return {};
    std::string line;
    while (std::getline(f, line)) {
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = line.substr(0, eq);
        auto trim = [](std::string& s) {
            while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.erase(s.begin());
            while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back())))  s.pop_back();
        };
        trim(key);
        if (key == "board") {
            std::string val = line.substr(eq + 1);
            trim(val);
            return val;
        }
    }
    return {};
}

// ── Validation helpers ────────────────────────────────────────────────────────

// Board IDs: alphanumeric + underscore, hyphen, colon, dot. Must be non-empty.
bool isSafeBoardId(const std::string& board) noexcept {
    if (board.empty()) return false;
    for (char c : board) {
        const unsigned char uc = static_cast<unsigned char>(c);
        if (!std::isalnum(uc) && c != '_' && c != '-' && c != ':' && c != '.') {
            return false;
        }
    }
    return true;
}

// Only allow known tools or names matching [a-zA-Z0-9._-]+.
bool isSafeToolName(const std::string& tool) noexcept {
    if (tool.empty()) return false;
    if (tool == "pio" || tool == "arduino-cli" || tool == "cmake" || tool == "ninja") {
        return true;
    }
    for (char c : tool) {
        const unsigned char uc = static_cast<unsigned char>(c);
        if (!std::isalnum(uc) && c != '-' && c != '_' && c != '.') return false;
    }
    return true;
}

// ── Process helpers ───────────────────────────────────────────────────────────

// Quote one argument for the platform shell to prevent word-splitting and injection.
std::string shellQuote(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 2);
    out += '"';
    for (char c : s) {
        if (c == '"')  { out += "\\\""; }
        else if (c == '\\') { out += "\\\\"; }
        else           { out += c; }
    }
    out += '"';
    return out;
}

// Build a complete shell command string: "tool" arg1 arg2 … 2>&1
std::string buildCommandString(const std::string& tool,
                               const std::vector<std::string>& args) {
    std::string cmd = shellQuote(tool);
    for (const auto& arg : args) {
        cmd += ' ';
        cmd += shellQuote(arg);
    }
    cmd += " 2>&1";
    return cmd;
}

} // namespace

// ─────────────────────────────────────────────────────────────────────────────
// FirmwareEngine — construction
// ─────────────────────────────────────────────────────────────────────────────

FirmwareEngine::FirmwareEngine() = default;

FirmwareEngine::FirmwareEngine(const registry::ComponentRegistryEngine* registry)
    : registry_(registry) {}

std::string FirmwareEngine::name() const {
    return "FirmwareEngine";
}

core::EngineStatus FirmwareEngine::status() const {
    return core::EngineStatus{
        .name    = name(),
        .state   = core::EngineState::Ready,
        .version = "0.1.0",
        .message = "Firmware Engine ready. Detects PlatformIO/Arduino/CMake projects, "
                   "validates bindings, and prepares safe build plans.",
    };
}

void FirmwareEngine::setRegistry(
    const registry::ComponentRegistryEngine* registry) noexcept {
    registry_ = registry;
}

// ── loadProject ──────────────────────────────────────────────────────────────

FirmwareLoadResult FirmwareEngine::loadProject(
    const std::filesystem::path& projectRoot) {
    FirmwareLoadResult result;
    targets_.clear();

    std::error_code ec;
    projectRoot_ = std::filesystem::absolute(projectRoot, ec);
    if (ec) {
        result.errorCode    = "INVALID_PATH";
        result.errorMessage = "Cannot resolve absolute path for: " + projectRoot.string();
        return result;
    }

    if (!std::filesystem::is_directory(projectRoot_, ec)) {
        result.errorCode    = "PROJECT_NOT_FOUND";
        result.errorMessage = "Project root is not a directory: " + projectRoot_.string();
        return result;
    }

    const std::filesystem::path runtimePath =
        projectRoot_ / "simulation" / "runtime.json";

    if (std::filesystem::exists(runtimePath, ec)) {
        targets_ = loadTargetsFromRuntime(runtimePath);
    }
    // Missing runtime.json is acceptable — project may not have firmware configured yet.

    result.success  = true;
    result.targets  = targets_;
    return result;
}

// ── detectFirmwareProjects ────────────────────────────────────────────────────

FirmwareDetectionResult FirmwareEngine::detectFirmwareProjects() const {
    FirmwareDetectionResult result;

    const std::filesystem::path firmwareDir = projectRoot_ / "firmware";
    std::error_code ec;

    if (!std::filesystem::exists(firmwareDir, ec)) {
        // Not an error — project simply has no firmware folder yet.
        return result;
    }
    if (!std::filesystem::is_directory(firmwareDir, ec)) {
        FirmwareDiagnostic d;
        d.severity     = FirmwareDiagnosticSeverity::Warning;
        d.code         = "firmware.not_a_directory";
        d.message      = "firmware/ exists but is not a directory.";
        d.reason       = "firmware/ must be a directory containing firmware sub-projects.";
        d.suggestedFix = "Replace the file at firmware/ with a directory.";
        result.diagnostics.push_back(std::move(d));
        return result;
    }

    for (const auto& entry : std::filesystem::directory_iterator(firmwareDir, ec)) {
        if (!entry.is_directory()) continue;
        auto proj = detectProject(entry.path());

        if (proj.framework == FirmwareFramework::Unknown) {
            FirmwareDiagnostic d;
            d.severity     = FirmwareDiagnosticSeverity::Warning;
            d.code         = "firmware.unknown_project_type";
            d.message      = "Unknown firmware project type in: " +
                             entry.path().filename().string();
            d.reason       = "No platformio.ini, .ino sketch, or embedded CMakeLists.txt found.";
            d.suggestedFix = "Add a platformio.ini or .ino file to identify the firmware framework.";
            result.diagnostics.push_back(std::move(d));
        }

        result.discovered.push_back(std::move(proj));
    }

    return result;
}

// ── validateBindings ──────────────────────────────────────────────────────────

FirmwareValidationResult FirmwareEngine::validateBindings() const {
    FirmwareValidationResult result;
    bool allValid = true;

    for (const auto& t : targets_) {
        // Rule 1: project path must exist and be a directory.
        if (t.projectPath.empty()) {
            FirmwareDiagnostic d;
            d.severity     = FirmwareDiagnosticSeverity::Error;
            d.code         = "firmware.missing_project_path";
            d.message      = "Firmware target '" + t.targetId + "' has no project path.";
            d.reason       = "projectPath is required to locate firmware source.";
            d.suggestedFix = "Set a valid projectPath in simulation/runtime.json targets.";
            d.targetId     = t.targetId;
            result.diagnostics.push_back(std::move(d));
            allValid = false;
            continue;
        }

        std::error_code ec;
        if (!std::filesystem::is_directory(t.projectPath, ec)) {
            FirmwareDiagnostic d;
            d.severity     = FirmwareDiagnosticSeverity::Error;
            d.code         = "firmware.project_path_not_found";
            d.message      = "Firmware project directory not found: " + t.projectPath.string();
            d.reason       = "The projectPath does not exist or is not a directory.";
            d.suggestedFix = "Create the firmware project directory or correct the path in runtime.json.";
            d.targetId     = t.targetId;
            result.diagnostics.push_back(std::move(d));
            allValid = false;
        }

        // Rule 2: bound hardware instance must be specified.
        if (t.instanceId.empty()) {
            FirmwareDiagnostic d;
            d.severity     = FirmwareDiagnosticSeverity::Error;
            d.code         = "firmware.missing_instance_binding";
            d.message      = "Firmware target '" + t.targetId + "' has no hardware instance binding.";
            d.reason       = "instanceId maps firmware to a component in the hardware graph.";
            d.suggestedFix = "Set instanceId to the hardware graph component this firmware runs on.";
            d.targetId     = t.targetId;
            result.diagnostics.push_back(std::move(d));
            allValid = false;
        }

        // Rule 3: board must be present and safe.
        if (t.board.empty()) {
            FirmwareDiagnostic d;
            d.severity     = FirmwareDiagnosticSeverity::Warning;
            d.code         = "firmware.missing_board";
            d.message      = "Firmware target '" + t.targetId + "' has no board specified.";
            d.reason       = "Board ID is required for build plan creation and compatibility validation.";
            d.suggestedFix = "Set board (e.g. 'esp32dev') in simulation/runtime.json.";
            d.targetId     = t.targetId;
            result.diagnostics.push_back(std::move(d));
        } else if (!isSafeBoardId(t.board)) {
            FirmwareDiagnostic d;
            d.severity     = FirmwareDiagnosticSeverity::Error;
            d.code         = "firmware.invalid_board_id";
            d.message      = "Board ID '" + t.board + "' contains unsafe characters.";
            d.reason       = "Board IDs must contain only alphanumeric, hyphen, underscore, colon, or dot characters.";
            d.suggestedFix = "Use a valid PlatformIO or Arduino FQBN board identifier.";
            d.targetId     = t.targetId;
            result.diagnostics.push_back(std::move(d));
            allValid = false;
        }

        // Rule 4: artifact path must not escape the project directory.
        if (!t.buildArtifact.empty() && !t.projectPath.empty()) {
            if (!isArtifactPathSafe(t.projectPath, t.buildArtifact)) {
                FirmwareDiagnostic d;
                d.severity     = FirmwareDiagnosticSeverity::Error;
                d.code         = "firmware.unsafe_artifact_path";
                d.message      = "Build artifact path escapes the project directory: " +
                                 t.buildArtifact.string();
                d.reason       = "Artifact paths must remain within the firmware project directory.";
                d.suggestedFix = "Use a relative path like '.pio/build/esp32dev/firmware.bin'.";
                d.targetId     = t.targetId;
                result.diagnostics.push_back(std::move(d));
                allValid = false;
            }
        }

        // Rule 5: framework must be recognized.
        if (t.framework == FirmwareFramework::Unknown) {
            FirmwareDiagnostic d;
            d.severity     = FirmwareDiagnosticSeverity::Warning;
            d.code         = "firmware.unknown_framework";
            d.message      = "Firmware target '" + t.targetId + "' has unknown framework.";
            d.reason       = "Framework must be one of: platformio, arduino-cli, cmake-embedded.";
            d.suggestedFix = "Set the framework field in runtime.json to a supported value.";
            d.targetId     = t.targetId;
            result.diagnostics.push_back(std::move(d));
        }

        // Rule 6: if a registry is available, verify the bound component supports firmware.
        if (registry_ && !t.instanceId.empty()) {
            // Component registry is keyed by componentId, not instanceId.
            // The graph engine owns the instanceId→componentId mapping.
            // FirmwareEngine defers the deep instance lookup to the graph engine;
            // here we only emit a hint if the registry is empty (misconfigured).
            if (registry_->componentCount() == 0) {
                FirmwareDiagnostic d;
                d.severity     = FirmwareDiagnosticSeverity::Info;
                d.code         = "firmware.empty_registry";
                d.message      = "Component registry is empty; board compatibility cannot be verified.";
                d.reason       = "Load the component registry before validating firmware bindings.";
                d.suggestedFix = "Call loadRegistry() before validateBindings().";
                d.targetId     = t.targetId;
                result.diagnostics.push_back(std::move(d));
            }
        }
    }

    result.valid = allValid;
    return result;
}

// ── createBuildPlan ───────────────────────────────────────────────────────────

FirmwareBuildPlanResult FirmwareEngine::createBuildPlan(
    const std::string& targetId) const {
    FirmwareBuildPlanResult result;
    result.targetId = targetId;

    const FirmwareTarget* target = nullptr;
    for (const auto& t : targets_) {
        if (t.targetId == targetId) { target = &t; break; }
    }
    if (!target) {
        result.errorCode    = "TARGET_NOT_FOUND";
        result.errorMessage = "Firmware target '" + targetId + "' not found. "
                              "Call loadProject() first and confirm the target ID.";
        return result;
    }

    if (!isSafeBoardId(target->board) && !target->board.empty()) {
        result.errorCode    = "UNSAFE_BOARD_ID";
        result.errorMessage = "Board ID '" + target->board +
                              "' is not safe for use in build commands. "
                              "Use only alphanumeric, hyphen, underscore, colon, or dot characters.";
        return result;
    }

    FirmwareBuildCommand cmd;
    cmd.workingDir = target->projectPath;

    switch (target->framework) {
        case FirmwareFramework::PlatformIO:
            cmd.tool = "pio";
            // "pio run -e <board>" — workingDir is the platformio project root.
            cmd.args = {"run"};
            if (!target->board.empty()) {
                cmd.args.push_back("-e");
                cmd.args.push_back(target->board);
            }
            break;

        case FirmwareFramework::ArduinoCLI:
            cmd.tool = "arduino-cli";
            // "arduino-cli compile --fqbn <board> <projectPath>"
            cmd.args = {"compile", "--fqbn", target->board,
                        target->projectPath.string()};
            break;

        case FirmwareFramework::CMakeEmbedded:
            cmd.tool = "cmake";
            // "cmake --build <build-dir>"
            cmd.args = {"--build", (target->projectPath / "build").string()};
            break;

        case FirmwareFramework::Unknown:
            result.errorCode    = "UNKNOWN_FRAMEWORK";
            result.errorMessage = "Cannot create build plan for target '" + targetId +
                                  "': framework is not set. "
                                  "Set framework to 'platformio', 'arduino-cli', or 'cmake-embedded' "
                                  "in simulation/runtime.json.";
            return result;
    }

    if (!isSafeToolName(cmd.tool)) {
        result.errorCode    = "UNSAFE_TOOL_NAME";
        result.errorMessage = "Derived tool name '" + cmd.tool +
                              "' failed the safety check. This is an internal error.";
        return result;
    }

    result.success = true;
    result.command = std::move(cmd);
    return result;
}

// ── buildTarget ──────────────────────────────────────────────────────────────

FirmwareBuildResult FirmwareEngine::buildTarget(const std::string& targetId) const {
    FirmwareBuildResult result;

    const auto planResult = createBuildPlan(targetId);
    if (!planResult.success) {
        result.errorCode    = planResult.errorCode;
        result.errorMessage = planResult.errorMessage;
        return result;
    }

    const auto& cmd = planResult.command;

    if (!toolExists(cmd.tool)) {
        result.errorCode    = "BUILD_TOOL_NOT_FOUND";
        result.errorMessage = "Build tool '" + cmd.tool + "' was not found in PATH. "
                              "Install " + cmd.tool +
                              " and ensure it is accessible from the command line.";
        FirmwareDiagnostic d;
        d.severity     = FirmwareDiagnosticSeverity::Error;
        d.code         = "firmware.build_tool_missing";
        d.message      = "Build tool '" + cmd.tool + "' not found in PATH.";
        d.reason       = "The build tool must be installed and in PATH before building.";
        d.suggestedFix = "Install " + cmd.tool + " and verify with: " + cmd.tool + " --version";
        d.targetId     = targetId;
        result.diagnostics.push_back(std::move(d));
        return result;
    }

    const auto [exitCode, output] = runProcess(cmd.tool, cmd.args, cmd.workingDir);
    result.exitCode = exitCode;
    result.output   = output;

    if (exitCode != 0) {
        result.errorCode    = "BUILD_FAILED";
        result.errorMessage = "Build exited with code " + std::to_string(exitCode) +
                              " for target '" + targetId + "'.";
        FirmwareDiagnostic d;
        d.severity     = FirmwareDiagnosticSeverity::Error;
        d.code         = "firmware.build_failed";
        d.message      = "Build failed for target '" + targetId +
                         "' (exit code " + std::to_string(exitCode) + ").";
        d.reason       = "The build tool returned a non-zero exit code.";
        d.suggestedFix = "Review the build output for compiler errors and fix them.";
        d.targetId     = targetId;
        result.diagnostics.push_back(std::move(d));
        return result;
    }

    // Locate artifact if one is configured.
    for (const auto& t : targets_) {
        if (t.targetId != targetId) continue;
        if (t.buildArtifact.empty()) break;

        const std::filesystem::path artifactPath =
            t.buildArtifact.is_absolute()
            ? t.buildArtifact
            : t.projectPath / t.buildArtifact;

        std::error_code ec;
        if (std::filesystem::exists(artifactPath, ec)) {
            result.artifactPath = artifactPath;
        }
        break;
    }

    result.success = true;
    return result;
}

// ── listTargets ───────────────────────────────────────────────────────────────

std::vector<FirmwareTarget> FirmwareEngine::listTargets() const {
    return targets_;
}

// ── Private: detectProject ────────────────────────────────────────────────────

FirmwareProject FirmwareEngine::detectProject(
    const std::filesystem::path& dir) const {
    FirmwareProject proj;
    proj.projectPath = dir;

    if (hasPlatformIoIni(dir)) {
        proj.framework    = FirmwareFramework::PlatformIO;
        proj.detectedBoard = parsePioBoard(dir / "platformio.ini");
    } else if (hasInoFile(dir)) {
        proj.framework  = FirmwareFramework::ArduinoCLI;
        proj.sketchName = dir.filename().string();
    } else if (hasCMakeEmbedded(dir)) {
        proj.framework = FirmwareFramework::CMakeEmbedded;
    } else {
        proj.framework = FirmwareFramework::Unknown;
    }

    return proj;
}

// ── Private: loadTargetsFromRuntime ──────────────────────────────────────────

std::vector<FirmwareTarget> FirmwareEngine::loadTargetsFromRuntime(
    const std::filesystem::path& runtimePath) const {
    std::vector<FirmwareTarget> targets;

    const auto jsonOpt = readJsonFile(runtimePath);
    if (!jsonOpt.has_value()) return targets;

    const auto& j = *jsonOpt;
    if (!j.contains("targets") || !j.at("targets").is_array()) return targets;

    for (const auto& item : j.at("targets")) {
        try {
            FirmwareTarget t;
            t.targetId   = item.value("targetId",   "");
            t.instanceId = item.value("instanceId", "");
            t.framework  = frameworkFromString(item.value("framework", "unknown"));
            t.board      = item.value("board",      "");

            const std::string rawPath = item.value("projectPath", "");
            if (!rawPath.empty()) {
                std::filesystem::path p(rawPath);
                // Relative paths are resolved against the project root.
                if (p.is_relative()) {
                    p = projectRoot_ / p;
                }
                std::error_code ec;
                t.projectPath = std::filesystem::weakly_canonical(p, ec);
            }

            const std::string artifact = item.value("buildArtifact", "");
            if (!artifact.empty()) {
                t.buildArtifact = std::filesystem::path(artifact);
            }

            if (!t.targetId.empty()) {
                targets.push_back(std::move(t));
            }
        } catch (...) {
            // Silently skip malformed target entries; loadProject callers can run
            // validateBindings() to surface any downstream issues.
        }
    }

    return targets;
}

// ── Private: isArtifactPathSafe ───────────────────────────────────────────────

bool FirmwareEngine::isArtifactPathSafe(
    const std::filesystem::path& projectPath,
    const std::filesystem::path& artifactPath) const {
    std::error_code ec;

    const std::filesystem::path absProject =
        std::filesystem::weakly_canonical(projectPath, ec);

    const std::filesystem::path absArtifact =
        artifactPath.is_absolute()
        ? std::filesystem::weakly_canonical(artifactPath, ec)
        : std::filesystem::weakly_canonical(projectPath / artifactPath, ec);

    // Check prefix: absArtifact must start with absProject + separator.
    const std::string projStr     = absProject.string();
    const std::string artifactStr = absArtifact.string();

    if (artifactStr.size() < projStr.size()) return false;
    if (artifactStr.substr(0, projStr.size()) != projStr) return false;

    // The next character (if any) must be a path separator to avoid
    // false matches like "/project-suffix/" vs "/project/".
    if (artifactStr.size() > projStr.size()) {
        const char next = artifactStr[projStr.size()];
        if (next != '/' && next != '\\') return false;
    }

    return true;
}

// ── Private: toolExists ───────────────────────────────────────────────────────

bool FirmwareEngine::toolExists(const std::string& tool) const {
    // Scan PATH directories without launching a subprocess.
    const char* pathEnv = std::getenv("PATH");
    if (!pathEnv) return false;

    const std::string pathStr(pathEnv);
    std::error_code ec;

#if defined(_WIN32)
    const char sep = ';';
    static constexpr const char* kExts[] = {".exe", ".cmd", ".bat", ""};
#else
    const char sep = ':';
    static constexpr const char* kExts[] = {""};
#endif

    std::istringstream ss(pathStr);
    std::string dir;
    while (std::getline(ss, dir, sep)) {
        if (dir.empty()) continue;
        for (const char* ext : kExts) {
            const std::filesystem::path candidate =
                std::filesystem::path(dir) / (tool + ext);
            if (std::filesystem::exists(candidate, ec)) return true;
        }
    }
    return false;
}

// ── Private: runProcess ───────────────────────────────────────────────────────

std::pair<int, std::string> FirmwareEngine::runProcess(
    const std::string& tool,
    const std::vector<std::string>& args,
    const std::filesystem::path& workingDir) const {
    const std::string cmdStr = buildCommandString(tool, args);

    // Temporarily change working directory for the subprocess.
    std::error_code ec;
    const std::filesystem::path savedDir = std::filesystem::current_path(ec);

    if (!workingDir.empty() && std::filesystem::is_directory(workingDir, ec)) {
        std::filesystem::current_path(workingDir, ec);
        if (ec) {
            return {-1, "Failed to change working directory to: " + workingDir.string()};
        }
    }

#if defined(_WIN32)
    FILE* pipe = _popen(cmdStr.c_str(), "r");
#else
    FILE* pipe = popen(cmdStr.c_str(), "r");
#endif

    if (!pipe) {
        if (!savedDir.empty()) std::filesystem::current_path(savedDir, ec);
        return {-1, "Failed to start process: " + cmdStr};
    }

    std::string output;
    char buf[512];
    while (std::fgets(buf, sizeof(buf), pipe)) {
        output += buf;
    }

#if defined(_WIN32)
    const int exitCode = _pclose(pipe);
#else
    const int pcloseResult = pclose(pipe);
    const int exitCode = WIFEXITED(pcloseResult) ? WEXITSTATUS(pcloseResult) : -1;
#endif

    if (!savedDir.empty()) std::filesystem::current_path(savedDir, ec);
    return {exitCode, output};
}

} // namespace nexussim::firmware
