#pragma once

#include <nexussim/core/EngineStatus.hpp>
#include <nexussim/core/Result.hpp>

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace nexussim::project {

// Resolved workspace paths for a NexusSim project on disk. Mirrors the
// TypeScript ProjectWorkspace shape in @nexussim/project-engine so the
// daemon and TS client agree on layout.
struct ProjectWorkspace {
  std::filesystem::path rootDir;
  std::filesystem::path manifestPath;      // <root>/nexus.project.json
  std::filesystem::path hardwareDir;       // <root>/hardware
  std::filesystem::path physicalDir;       // <root>/physical
  std::filesystem::path firmwareDir;       // <root>/firmware
  std::filesystem::path simulationDir;     // <root>/simulation
  std::filesystem::path componentsDir;     // <root>/components
  std::filesystem::path pluginsDir;        // <root>/plugins
  std::filesystem::path assetsDir;         // <root>/assets
  std::filesystem::path logsDir;           // <root>/logs
  std::filesystem::path nexussimDir;       // <root>/.nexussim
  std::filesystem::path cacheDir;          // <root>/.nexussim/cache

  // Workspace JSON file paths (populated by resolveProjectPaths).
  // These are the authoritative per-engine state files.
  std::filesystem::path topologyPath;         // hardware/topology.json
  std::filesystem::path schematicPath;        // hardware/schematic.json
  std::filesystem::path physicalLayoutPath;   // physical/physical-layout.json
  std::filesystem::path runtimePath;          // simulation/runtime.json
  std::filesystem::path diagnosticsPath;      // simulation/diagnostics.json
  std::filesystem::path localComponentsPath;  // components/local-components.json
  std::filesystem::path enabledPluginsPath;   // plugins/enabled-plugins.json
};

// Minimal in-memory project manifest. Mirrors the JSON Schema in
// packages/schema/schemas/project.schema.json. Hardware graph / physical
// layout payloads are owned by their dedicated engines and are not copied
// here.
struct ProjectMetadata {
  std::string id;
  std::string name;
  std::string version;
  std::string description;
  std::string author;
  std::string createdAt;   // ISO-8601 UTC
  std::string modifiedAt;  // ISO-8601 UTC
};

struct ProjectManifest {
  std::string schemaVersion;
  ProjectMetadata project;
  std::string defaultScenario;
  double simulationTimeScale{1.0};
  std::string generator;
  std::string generatorVersion;
};

// Input for createProject.
struct CreateProjectRequest {
  std::filesystem::path parentDirectory;
  std::string projectName;
};

// Returned by createProject and openProject.
struct ProjectResult {
  bool success{false};
  std::filesystem::path projectPath;
  std::optional<ProjectManifest> manifest;
  std::string errorCode;
  std::string errorMessage;

  static ProjectResult ok(std::filesystem::path path, ProjectManifest m) {
    ProjectResult r;
    r.success   = true;
    r.projectPath = std::move(path);
    r.manifest  = std::move(m);
    return r;
  }

  static ProjectResult err(std::string code, std::string message) {
    ProjectResult r;
    r.success      = false;
    r.errorCode    = std::move(code);
    r.errorMessage = std::move(message);
    return r;
  }
};

// Returned by validateProject.
struct ProjectValidationResult {
  bool valid{true};
  std::vector<std::string> errors;    // Fatal problems; valid = false when non-empty
  std::vector<std::string> warnings;  // Non-fatal problems
};

// Authoritative Project Engine for NexusSim.
//
// Owns local project truth: workspace paths, on-disk folder layout, and the
// in-memory manifest.
class ProjectEngine {
public:
  ProjectEngine();

  core::EngineStatus status() const;
  std::string name() const;

  // Resolve a project root directory into a fully-populated ProjectWorkspace.
  // Returns an error result on an empty or invalid input. Does not touch the
  // filesystem.
  core::Result<ProjectWorkspace> resolveProjectPaths(const std::string& rootDir) const;

  // Create the on-disk folder layout for a project workspace.
  // Idempotent: existing directories are left alone.
  core::Result<bool> ensureWorkspaceDirs(const ProjectWorkspace& workspace) const;

  // Build a default manifest for a fresh project. When projectId is empty a
  // slug derived from the name is used; callers that need a UUID should
  // generate one and pass it explicitly.
  ProjectManifest createDefaultManifest(const std::string& name,
                                        const std::string& projectId = "") const;

  // Validate an in-memory manifest. On error, the result message describes
  // the first problem found.
  core::Result<bool> validateManifest(const ProjectManifest& manifest) const;

  // --- Full project lifecycle API ---

  // Create a new project on disk.
  // Creates workspace directories, writes nexus.project.json, and writes
  // default workspace JSON files (topology, schematic, physical-layout, etc.).
  // Fails with PROJECT_ALREADY_EXISTS if the target directory already exists.
  ProjectResult createProject(const CreateProjectRequest& request) const;

  // Open an existing project from disk.
  // Validates that the root and manifest exist, parses the manifest, and
  // validates the manifest contents.
  ProjectResult openProject(const std::filesystem::path& projectPath) const;

  // Validate a project structure on disk.
  // Checks required directories and files, manifest parseability, and manifest
  // field validity. Missing workspace files are reported as warnings; missing
  // manifest or invalid JSON are errors.
  ProjectValidationResult validateProject(const std::filesystem::path& projectPath) const;

  // Persist manifest to disk, updating modifiedAt to the current time.
  // The manifest parameter is updated in place.
  core::Result<bool> saveProject(const ProjectWorkspace& workspace,
                                  ProjectManifest& manifest) const;

  static std::string sanitizeProjectName(const std::string& raw);
};

} // namespace nexussim::project
