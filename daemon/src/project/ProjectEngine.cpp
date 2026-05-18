#include <nexussim/project/ProjectEngine.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <limits>
#include <random>
#include <sstream>
#include <string>
#include <system_error>

namespace nexussim::project {

namespace {

constexpr const char* kSchemaVersion    = "0.1.0";
constexpr const char* kProjectVersion   = "0.1.0";
constexpr const char* kGenerator        = "nexussim-project-engine";
constexpr const char* kGeneratorVersion = "0.1.0";
constexpr const char* kDefaultScenario  = "default";
constexpr std::size_t kMaxProjectNameLength = 200;

// ISO-8601 UTC timestamp with millisecond precision.
std::string iso8601Now() {
  using namespace std::chrono;
  const auto now = system_clock::now();
  const auto t   = system_clock::to_time_t(now);
  const auto ms  = duration_cast<milliseconds>(now.time_since_epoch()) % 1000;

  std::tm tm{};
#if defined(_WIN32)
  gmtime_s(&tm, &t);
#else
  gmtime_r(&t, &tm);
#endif

  std::ostringstream oss;
  oss << std::put_time(&tm, "%Y-%m-%dT%H:%M:%S")
      << '.' << std::setw(3) << std::setfill('0') << ms.count() << 'Z';
  return oss.str();
}

std::string trimEnds(const std::string& value) {
  const auto first = value.find_first_not_of(" \t\r\n");
  if (first == std::string::npos) {
    return {};
  }
  const auto last = value.find_last_not_of(" \t\r\n");
  return value.substr(first, last - first + 1);
}

// Convert a display name to a lowercase-slug suitable for use as a project ID.
std::string slugify(const std::string& value) {
  std::string out;
  out.reserve(value.size());
  for (char c : value) {
    const unsigned char uc = static_cast<unsigned char>(c);
    if (std::isalnum(uc)) {
      out.push_back(static_cast<char>(std::tolower(uc)));
    } else if (c == ' ' || c == '-' || c == '_') {
      if (!out.empty() && out.back() != '-') {
        out.push_back('-');
      }
    }
  }
  while (!out.empty() &&
         (out.front() == '-' ||
          !std::isalnum(static_cast<unsigned char>(out.front())))) {
    out.erase(out.begin());
  }
  while (!out.empty() && out.back() == '-') {
    out.pop_back();
  }
  if (out.empty()) {
    out = "project";
  }
  return out;
}

// Minimal RFC-4122 UUID v4 using <random>.
std::string generateUuidV4() {
  std::random_device rd;
  std::mt19937_64 gen(rd());
  std::uniform_int_distribution<std::uint64_t> dist(
      0, std::numeric_limits<std::uint64_t>::max());

  // Set version (4) in bits 12-15 of hi, and variant (10) in bits 62-63 of lo.
  const std::uint64_t hi =
      (dist(gen) & 0xFFFFFFFFFFFF0FFFull) | 0x0000000000004000ull;
  const std::uint64_t lo =
      (dist(gen) & 0x3FFFFFFFFFFFFFFFull) | 0x8000000000000000ull;

  // Format: xxxxxxxx-xxxx-4xxx-yxxx-xxxxxxxxxxxx  (36 chars + NUL)
  char buf[37];
  std::snprintf(buf, sizeof(buf),
      "%08x-%04x-%04x-%04x-%012llx",
      static_cast<unsigned int>(hi >> 32),
      static_cast<unsigned int>((hi >> 16) & 0xFFFFu),
      static_cast<unsigned int>(hi & 0xFFFFu),
      static_cast<unsigned int>(lo >> 48),
      static_cast<unsigned long long>(lo & 0x0000FFFFFFFFFFFFull));
  return buf;
}

bool isValidProjectId(const std::string& id) {
  if (id.empty()) {
    return false;
  }
  const unsigned char front = static_cast<unsigned char>(id.front());
  if (!std::islower(front) && !std::isdigit(front)) {
    return false;
  }
  for (char c : id) {
    const unsigned char uc = static_cast<unsigned char>(c);
    const bool ok = std::isdigit(uc) ||
                    (std::isalpha(uc) && std::islower(uc)) ||
                    c == '-';
    if (!ok) {
      return false;
    }
  }
  return true;
}

bool isValidSemver(const std::string& v) {
  if (v.empty()) {
    return false;
  }
  std::size_t i = 0;
  for (int part = 0; part < 3; ++part) {
    if (i >= v.size() || !std::isdigit(static_cast<unsigned char>(v[i]))) {
      return false;
    }
    while (i < v.size() && std::isdigit(static_cast<unsigned char>(v[i]))) {
      ++i;
    }
    if (part < 2) {
      if (i >= v.size() || v[i] != '.') {
        return false;
      }
      ++i;
    }
  }
  if (i == v.size()) {
    return true;
  }
  if (v[i] != '-') {
    return false;
  }
  ++i;
  if (i == v.size()) {
    return false;
  }
  for (; i < v.size(); ++i) {
    const unsigned char uc = static_cast<unsigned char>(v[i]);
    const bool ok = std::isdigit(uc) ||
                    (std::isalpha(uc) && std::islower(uc)) ||
                    v[i] == '.' || v[i] == '-';
    if (!ok) {
      return false;
    }
  }
  return true;
}

// Returns true if the name contains characters that Windows forbids in
// directory names or that are unsafe cross-platform.
bool hasInvalidFilesystemChars(const std::string& name) {
  // Windows-forbidden chars
  for (char c : name) {
    const unsigned char uc = static_cast<unsigned char>(c);
    if (uc < 0x20) {
      return true;  // control characters
    }
    switch (c) {
      case '\\': case '/': case ':': case '*':
      case '?':  case '"': case '<': case '>': case '|':
        return true;
      default:
        break;
    }
  }
  // Reserved names
  if (name == "." || name == "..") {
    return true;
  }
  return false;
}

// Write a JSON value to a file with 2-space indentation.
bool writeJsonFile(const std::filesystem::path& path,
                   const nlohmann::json& j) {
  std::ofstream ofs(path);
  if (!ofs.is_open()) {
    return false;
  }
  ofs << j.dump(2) << '\n';
  return ofs.good();
}

// Read and parse a JSON file. Returns nullopt on I/O or parse error.
std::optional<nlohmann::json> readJsonFile(const std::filesystem::path& path) {
  std::ifstream ifs(path);
  if (!ifs.is_open()) {
    return std::nullopt;
  }
  try {
    nlohmann::json j;
    ifs >> j;
    return j;
  } catch (...) {
    return std::nullopt;
  }
}

// Serialize a ProjectManifest to the full on-disk JSON shape (schema-compliant).
nlohmann::json manifestToJson(const ProjectManifest& m) {
  nlohmann::json proj = {
      {"id",         m.project.id},
      {"name",       m.project.name},
      {"version",    m.project.version},
      {"createdAt",  m.project.createdAt},
      {"modifiedAt", m.project.modifiedAt},
  };
  if (!m.project.description.empty()) {
    proj["description"] = m.project.description;
  }
  if (!m.project.author.empty()) {
    proj["author"] = m.project.author;
  }

  nlohmann::json j;
  j["schemaVersion"]  = m.schemaVersion;
  j["project"]        = std::move(proj);
  j["hardwareGraph"]  = {
      {"nodes",       nlohmann::json::array()},
      {"connections", nlohmann::json::array()},
  };
  j["physicalLayout"] = {
      {"zones",      nlohmann::json::array()},
      {"placements", nlohmann::json::array()},
  };
  j["firmware"]       = {{"bindings", nlohmann::json::array()}};
  j["simulation"]     = {
      {"defaultScenario", m.defaultScenario},
      {"timeScale",       m.simulationTimeScale},
  };
  j["metadata"]       = {
      {"generator",        m.generator},
      {"generatorVersion", m.generatorVersion},
  };
  return j;
}

// Deserialize a ProjectManifest from a parsed JSON value.
// Returns nullopt if required fields are missing.
std::optional<ProjectManifest> jsonToManifest(const nlohmann::json& j) {
  try {
    ProjectManifest m;
    m.schemaVersion = j.at("schemaVersion").get<std::string>();

    const auto& proj = j.at("project");
    m.project.id          = proj.at("id").get<std::string>();
    m.project.name        = proj.at("name").get<std::string>();
    m.project.version     = proj.at("version").get<std::string>();
    m.project.createdAt   = proj.value("createdAt",   "");
    m.project.modifiedAt  = proj.value("modifiedAt",  "");
    m.project.description = proj.value("description", "");
    m.project.author      = proj.value("author",      "");

    if (j.contains("simulation")) {
      m.defaultScenario     = j["simulation"].value("defaultScenario", kDefaultScenario);
      m.simulationTimeScale = j["simulation"].value("timeScale", 1.0);
    } else {
      m.defaultScenario     = kDefaultScenario;
      m.simulationTimeScale = 1.0;
    }

    if (j.contains("metadata")) {
      m.generator        = j["metadata"].value("generator",        kGenerator);
      m.generatorVersion = j["metadata"].value("generatorVersion", kGeneratorVersion);
    } else {
      m.generator        = kGenerator;
      m.generatorVersion = kGeneratorVersion;
    }

    return m;
  } catch (...) {
    return std::nullopt;
  }
}

// Write all default workspace JSON files for a freshly-created project.
void writeDefaultWorkspaceFiles(const ProjectWorkspace& ws) {
  writeJsonFile(ws.topologyPath, {
      {"schemaVersion", "1.0.0"},
      {"nodes",         nlohmann::json::array()},
      {"connections",   nlohmann::json::array()},
  });
  writeJsonFile(ws.schematicPath, {
      {"schemaVersion", "1.0.0"},
      {"components",    nlohmann::json::array()},
      {"nets",          nlohmann::json::array()},
  });
  writeJsonFile(ws.physicalLayoutPath, {
      {"schemaVersion", "1.0.0"},
      {"layoutMode",    "2d-layered"},
      {"layers",        nlohmann::json::array()},
      {"placements",    nlohmann::json::array()},
  });
  writeJsonFile(ws.runtimePath, {
      {"schemaVersion", "1.0.0"},
      {"runtimeState",  "not_started"},
      {"targets",       nlohmann::json::array()},
  });
  writeJsonFile(ws.diagnosticsPath, {
      {"schemaVersion", "1.0.0"},
      {"problems",      nlohmann::json::array()},
  });
  writeJsonFile(ws.localComponentsPath, {
      {"schemaVersion", "1.0.0"},
      {"components",    nlohmann::json::array()},
  });
  writeJsonFile(ws.enabledPluginsPath, {
      {"schemaVersion", "1.0.0"},
      {"plugins",       nlohmann::json::array()},
  });
}

} // anonymous namespace

// -----------------------------------------------------------------------------
// ProjectEngine implementation
// -----------------------------------------------------------------------------

ProjectEngine::ProjectEngine() = default;

std::string ProjectEngine::name() const {
  return "ProjectEngine";
}

core::EngineStatus ProjectEngine::status() const {
  return core::EngineStatus{
      .name    = name(),
      .state   = core::EngineState::Ready,
      .version = "0.1.0",
      .message = "Project Engine ready. Owns local project paths, layout and manifest model.",
  };
}

std::string ProjectEngine::sanitizeProjectName(const std::string& raw) {
  std::string trimmed = trimEnds(raw);
  if (trimmed.size() > kMaxProjectNameLength) {
    trimmed.resize(kMaxProjectNameLength);
  }
  return trimmed;
}

core::Result<ProjectWorkspace> ProjectEngine::resolveProjectPaths(
    const std::string& rootDir) const {
  const std::string trimmed = trimEnds(rootDir);
  if (trimmed.empty()) {
    return core::Result<ProjectWorkspace>::err(
        "INVALID_PROJECT_DIRECTORY",
        "Project directory must be a non-empty path.");
  }

  std::error_code ec;
  std::filesystem::path absolute = std::filesystem::absolute(trimmed, ec);
  if (ec) {
    return core::Result<ProjectWorkspace>::err(
        "INVALID_PROJECT_DIRECTORY",
        "Failed to resolve absolute path: " + ec.message());
  }

  ProjectWorkspace ws;
  ws.rootDir       = absolute;
  ws.manifestPath  = absolute / "nexus.project.json";
  ws.hardwareDir   = absolute / "hardware";
  ws.physicalDir   = absolute / "physical";
  ws.firmwareDir   = absolute / "firmware";
  ws.simulationDir = absolute / "simulation";
  ws.componentsDir = absolute / "components";
  ws.pluginsDir    = absolute / "plugins";
  ws.assetsDir     = absolute / "assets";
  ws.logsDir       = absolute / "logs";
  ws.nexussimDir   = absolute / ".nexussim";
  ws.cacheDir      = absolute / ".nexussim" / "cache";

  // Workspace JSON file paths derived from directory paths.
  ws.topologyPath        = ws.hardwareDir   / "topology.json";
  ws.schematicPath       = ws.hardwareDir   / "schematic.json";
  ws.physicalLayoutPath  = ws.physicalDir   / "physical-layout.json";
  ws.runtimePath         = ws.simulationDir / "runtime.json";
  ws.diagnosticsPath     = ws.simulationDir / "diagnostics.json";
  ws.localComponentsPath = ws.componentsDir / "local-components.json";
  ws.enabledPluginsPath  = ws.pluginsDir    / "enabled-plugins.json";

  return core::Result<ProjectWorkspace>::ok(std::move(ws));
}

core::Result<bool> ProjectEngine::ensureWorkspaceDirs(
    const ProjectWorkspace& workspace) const {
  const std::filesystem::path* dirs[] = {
      &workspace.rootDir,     &workspace.hardwareDir,   &workspace.physicalDir,
      &workspace.firmwareDir, &workspace.simulationDir, &workspace.componentsDir,
      &workspace.pluginsDir,  &workspace.assetsDir,     &workspace.logsDir,
      &workspace.nexussimDir, &workspace.cacheDir,
  };
  for (const auto* dir : dirs) {
    std::error_code ec;
    std::filesystem::create_directories(*dir, ec);
    if (ec) {
      return core::Result<bool>::err(
          "WORKSPACE_DIR_CREATE_FAILED",
          "Failed to create directory " + dir->string() + ": " + ec.message());
    }
  }
  return core::Result<bool>::ok(true);
}

ProjectManifest ProjectEngine::createDefaultManifest(
    const std::string& name, const std::string& projectId) const {
  const std::string sanitizedName = sanitizeProjectName(name);
  const std::string id = projectId.empty() ? slugify(sanitizedName) : projectId;
  const std::string now = iso8601Now();

  ProjectManifest m{};
  m.schemaVersion       = kSchemaVersion;
  m.project.id          = id;
  m.project.name        = sanitizedName;
  m.project.version     = kProjectVersion;
  m.project.createdAt   = now;
  m.project.modifiedAt  = now;
  m.defaultScenario     = kDefaultScenario;
  m.simulationTimeScale = 1.0;
  m.generator           = kGenerator;
  m.generatorVersion    = kGeneratorVersion;
  return m;
}

core::Result<bool> ProjectEngine::validateManifest(
    const ProjectManifest& manifest) const {
  if (!isValidSemver(manifest.schemaVersion)) {
    return core::Result<bool>::err(
        "MANIFEST_VALIDATION_FAILED",
        "schemaVersion must be semver (e.g. 0.1.0); got '" +
            manifest.schemaVersion + "'.");
  }
  if (!isValidProjectId(manifest.project.id)) {
    return core::Result<bool>::err(
        "MANIFEST_VALIDATION_FAILED",
        "project.id must match ^[a-z0-9][a-z0-9-]*$; got '" +
            manifest.project.id + "'.");
  }
  if (manifest.project.name.empty()) {
    return core::Result<bool>::err(
        "MANIFEST_VALIDATION_FAILED",
        "project.name must be a non-empty string.");
  }
  if (manifest.project.name.size() > kMaxProjectNameLength) {
    return core::Result<bool>::err(
        "MANIFEST_VALIDATION_FAILED",
        "project.name exceeds maximum length of " +
            std::to_string(kMaxProjectNameLength) + ".");
  }
  if (!isValidSemver(manifest.project.version)) {
    return core::Result<bool>::err(
        "MANIFEST_VALIDATION_FAILED",
        "project.version must be semver; got '" + manifest.project.version + "'.");
  }
  return core::Result<bool>::ok(true);
}

// --- Full project lifecycle API ---

ProjectResult ProjectEngine::createProject(
    const CreateProjectRequest& request) const {
  const std::string sanitizedName = sanitizeProjectName(request.projectName);
  if (sanitizedName.empty()) {
    return ProjectResult::err(
        "INVALID_PROJECT_NAME",
        "Project name must be a non-empty string after trimming whitespace.");
  }
  if (hasInvalidFilesystemChars(sanitizedName)) {
    return ProjectResult::err(
        "INVALID_PROJECT_NAME",
        "Project name '" + sanitizedName +
            "' contains characters that are not allowed in directory names "
            R"((\  /  :  *  ?  "  <  >  |).)");
  }

  const std::filesystem::path projectRoot = request.parentDirectory / sanitizedName;
  const auto resolveResult = resolveProjectPaths(projectRoot.string());
  if (resolveResult.isErr()) {
    return ProjectResult::err(
        resolveResult.error().code, resolveResult.error().message);
  }
  const ProjectWorkspace& ws = resolveResult.value();

  // Refuse to overwrite an existing directory.
  std::error_code ec;
  if (std::filesystem::exists(ws.rootDir, ec)) {
    return ProjectResult::err(
        "PROJECT_ALREADY_EXISTS",
        "Project directory already exists: " + ws.rootDir.string() +
            ". Choose a different project name or parent directory.");
  }

  const auto ensureResult = ensureWorkspaceDirs(ws);
  if (ensureResult.isErr()) {
    return ProjectResult::err(
        ensureResult.error().code, ensureResult.error().message);
  }

  // Use a UUID v4 as the project ID for freshly created projects.
  ProjectManifest manifest = createDefaultManifest(sanitizedName, generateUuidV4());

  const auto validateResult = validateManifest(manifest);
  if (validateResult.isErr()) {
    std::filesystem::remove_all(ws.rootDir, ec);
    return ProjectResult::err(
        validateResult.error().code, validateResult.error().message);
  }

  if (!writeJsonFile(ws.manifestPath, manifestToJson(manifest))) {
    std::filesystem::remove_all(ws.rootDir, ec);
    return ProjectResult::err(
        "MANIFEST_WRITE_FAILED",
        "Failed to write project manifest: " + ws.manifestPath.string());
  }

  // Write default workspace files. Failures here are best-effort; the project
  // is usable even if individual files are missing (validateProject will warn).
  writeDefaultWorkspaceFiles(ws);

  return ProjectResult::ok(ws.rootDir, manifest);
}

ProjectResult ProjectEngine::openProject(
    const std::filesystem::path& projectPath) const {
  const auto resolveResult = resolveProjectPaths(projectPath.string());
  if (resolveResult.isErr()) {
    return ProjectResult::err(
        resolveResult.error().code, resolveResult.error().message);
  }
  const ProjectWorkspace& ws = resolveResult.value();

  std::error_code ec;
  if (!std::filesystem::exists(ws.rootDir, ec)) {
    return ProjectResult::err(
        "PROJECT_NOT_FOUND",
        "Project directory does not exist: " + ws.rootDir.string());
  }
  if (!std::filesystem::is_directory(ws.rootDir, ec)) {
    return ProjectResult::err(
        "PROJECT_NOT_FOUND",
        "Project path is not a directory: " + ws.rootDir.string());
  }
  if (!std::filesystem::exists(ws.manifestPath, ec)) {
    return ProjectResult::err(
        "MANIFEST_NOT_FOUND",
        "Project manifest not found: " + ws.manifestPath.string() +
            ". Is this a valid NexusSim project directory?");
  }

  const auto jsonOpt = readJsonFile(ws.manifestPath);
  if (!jsonOpt.has_value()) {
    return ProjectResult::err(
        "MANIFEST_PARSE_FAILED",
        "Failed to parse project manifest: " + ws.manifestPath.string() +
            ". The file may be corrupted or contain invalid JSON.");
  }

  const auto manifestOpt = jsonToManifest(*jsonOpt);
  if (!manifestOpt.has_value()) {
    return ProjectResult::err(
        "MANIFEST_PARSE_FAILED",
        "Project manifest is missing required fields (id, name, version, "
        "schemaVersion). File: " + ws.manifestPath.string());
  }

  const auto validateResult = validateManifest(*manifestOpt);
  if (validateResult.isErr()) {
    return ProjectResult::err(
        validateResult.error().code, validateResult.error().message);
  }

  return ProjectResult::ok(ws.rootDir, *manifestOpt);
}

ProjectValidationResult ProjectEngine::validateProject(
    const std::filesystem::path& projectPath) const {
  ProjectValidationResult result;

  const auto resolveResult = resolveProjectPaths(projectPath.string());
  if (resolveResult.isErr()) {
    result.valid = false;
    result.errors.push_back(resolveResult.error().message);
    return result;
  }
  const ProjectWorkspace& ws = resolveResult.value();

  std::error_code ec;
  if (!std::filesystem::exists(ws.rootDir, ec)) {
    result.valid = false;
    result.errors.push_back(
        "Project root directory does not exist: " + ws.rootDir.string());
    return result;
  }

  // Required directories (missing = warning; project may still function).
  struct DirCheck { const std::filesystem::path* path; const char* label; };
  const DirCheck requiredDirs[] = {
      {&ws.hardwareDir,   "hardware"},
      {&ws.physicalDir,   "physical"},
      {&ws.firmwareDir,   "firmware"},
      {&ws.simulationDir, "simulation"},
      {&ws.componentsDir, "components"},
      {&ws.pluginsDir,    "plugins"},
      {&ws.logsDir,       "logs"},
      {&ws.nexussimDir,   ".nexussim"},
      {&ws.cacheDir,      ".nexussim/cache"},
  };
  for (const auto& d : requiredDirs) {
    if (!std::filesystem::exists(*d.path, ec)) {
      result.warnings.push_back(
          std::string("Missing workspace directory: ") + d.label);
    }
  }

  // Manifest is mandatory.
  if (!std::filesystem::exists(ws.manifestPath, ec)) {
    result.valid = false;
    result.errors.push_back(
        "Project manifest not found: nexus.project.json. "
        "This project cannot be opened.");
    return result;
  }

  const auto jsonOpt = readJsonFile(ws.manifestPath);
  if (!jsonOpt.has_value()) {
    result.valid = false;
    result.errors.push_back(
        "Project manifest contains invalid JSON or could not be read: " +
        ws.manifestPath.string());
    return result;
  }

  const auto manifestOpt = jsonToManifest(*jsonOpt);
  if (!manifestOpt.has_value()) {
    result.valid = false;
    result.errors.push_back(
        "Project manifest is missing required fields (id, name, version, "
        "schemaVersion). File: " + ws.manifestPath.string());
    return result;
  }

  const auto validateResult = validateManifest(*manifestOpt);
  if (validateResult.isErr()) {
    result.valid = false;
    result.errors.push_back(
        "Manifest validation failed: " + validateResult.error().message);
    return result;
  }

  // Workspace JSON files (missing = warning; invalid JSON = error).
  struct FileCheck { const std::filesystem::path* path; const char* label; };
  const FileCheck requiredFiles[] = {
      {&ws.topologyPath,        "hardware/topology.json"},
      {&ws.schematicPath,       "hardware/schematic.json"},
      {&ws.physicalLayoutPath,  "physical/physical-layout.json"},
      {&ws.runtimePath,         "simulation/runtime.json"},
      {&ws.diagnosticsPath,     "simulation/diagnostics.json"},
      {&ws.localComponentsPath, "components/local-components.json"},
      {&ws.enabledPluginsPath,  "plugins/enabled-plugins.json"},
  };
  for (const auto& f : requiredFiles) {
    if (!std::filesystem::exists(*f.path, ec)) {
      result.warnings.push_back(
          std::string("Missing workspace file: ") + f.label);
    } else if (!readJsonFile(*f.path).has_value()) {
      result.valid = false;
      result.errors.push_back(
          std::string("Workspace file contains invalid JSON: ") + f.label);
    }
  }

  if (!result.errors.empty()) {
    result.valid = false;
  }
  return result;
}

core::Result<bool> ProjectEngine::saveProject(
    const ProjectWorkspace& workspace, ProjectManifest& manifest) const {
  manifest.project.modifiedAt = iso8601Now();

  const auto validateResult = validateManifest(manifest);
  if (validateResult.isErr()) {
    return core::Result<bool>::err(
        validateResult.error().code,
        "Cannot save invalid manifest: " + validateResult.error().message);
  }

  if (!writeJsonFile(workspace.manifestPath, manifestToJson(manifest))) {
    return core::Result<bool>::err(
        "MANIFEST_WRITE_FAILED",
        "Failed to write project manifest: " + workspace.manifestPath.string());
  }

  return core::Result<bool>::ok(true);
}

} // namespace nexussim::project
