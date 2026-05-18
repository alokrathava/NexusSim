// ProjectEngine filesystem tests.
//
// These tests exercise the full create/open/validate/save lifecycle against
// real temp-directory I/O. Each test is self-contained: it creates a unique
// subdirectory under the system temp path and removes it on exit.

#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>

#include <nexussim/project/ProjectEngine.hpp>

namespace {

namespace fs = std::filesystem;
using nexussim::project::CreateProjectRequest;
using nexussim::project::ProjectEngine;
using nexussim::project::ProjectManifest;
using nexussim::project::ProjectResult;
using nexussim::project::ProjectValidationResult;

// Returns a unique temp base directory for a single test (does not create it).
fs::path testTempDir(const std::string& label) {
  return fs::temp_directory_path() / ("nexussim-fs-test-" + label);
}

// RAII guard that removes a directory tree on destruction.
struct TempGuard {
  fs::path path;
  ~TempGuard() {
    std::error_code ec;
    fs::remove_all(path, ec);
  }
};

// Write arbitrary text to a file, replacing its contents.
void overwriteFile(const fs::path& p, const std::string& content) {
  std::ofstream ofs(p, std::ios::trunc);
  ofs << content;
}

// ---------------------------------------------------------------------------
// Create project
// ---------------------------------------------------------------------------

void testCreateProjectSuccess() {
  const fs::path base = testTempDir("create-ok");
  TempGuard guard{base};

  ProjectEngine engine;
  CreateProjectRequest req;
  req.parentDirectory = base;
  req.projectName     = "TestRobot";

  const ProjectResult r = engine.createProject(req);
  assert(r.success);
  assert(!r.projectPath.empty());
  assert(r.manifest.has_value());
  assert(r.manifest->project.name == "TestRobot");
  assert(!r.manifest->project.id.empty());
  assert(!r.manifest->project.createdAt.empty());
  assert(!r.manifest->project.modifiedAt.empty());
}

void testCreateProjectAllDirectoriesExist() {
  const fs::path base = testTempDir("create-dirs");
  TempGuard guard{base};

  ProjectEngine engine;
  CreateProjectRequest req{base, "DirTest"};
  const ProjectResult r = engine.createProject(req);
  assert(r.success);

  const auto wsResult = engine.resolveProjectPaths(r.projectPath.string());
  assert(wsResult.isOk());
  const auto& ws = wsResult.value();

  assert(fs::exists(ws.hardwareDir));
  assert(fs::exists(ws.physicalDir));
  assert(fs::exists(ws.firmwareDir));
  assert(fs::exists(ws.simulationDir));
  assert(fs::exists(ws.componentsDir));
  assert(fs::exists(ws.pluginsDir));
  assert(fs::exists(ws.assetsDir));
  assert(fs::exists(ws.logsDir));
  assert(fs::exists(ws.cacheDir));
}

void testCreateProjectAllWorkspaceFilesExist() {
  const fs::path base = testTempDir("create-files");
  TempGuard guard{base};

  ProjectEngine engine;
  const ProjectResult r = engine.createProject({base, "FileTest"});
  assert(r.success);

  const auto wsResult = engine.resolveProjectPaths(r.projectPath.string());
  assert(wsResult.isOk());
  const auto& ws = wsResult.value();

  assert(fs::exists(ws.manifestPath));
  assert(fs::exists(ws.topologyPath));
  assert(fs::exists(ws.schematicPath));
  assert(fs::exists(ws.physicalLayoutPath));
  assert(fs::exists(ws.runtimePath));
  assert(fs::exists(ws.diagnosticsPath));
  assert(fs::exists(ws.localComponentsPath));
  assert(fs::exists(ws.enabledPluginsPath));
}

void testCreateProjectManifestHasRequiredFields() {
  const fs::path base = testTempDir("create-manifest");
  TempGuard guard{base};

  ProjectEngine engine;
  const ProjectResult r = engine.createProject({base, "FieldTest"});
  assert(r.success);
  assert(r.manifest.has_value());

  const auto& m = *r.manifest;
  assert(!m.schemaVersion.empty());
  assert(!m.project.id.empty());
  assert(m.project.name == "FieldTest");
  assert(!m.project.version.empty());
  assert(!m.project.createdAt.empty());
  assert(!m.project.modifiedAt.empty());
  // Verify manifest is valid per engine rules
  assert(engine.validateManifest(m).isOk());
}

void testCreateProjectGeneratesUuidId() {
  const fs::path base = testTempDir("create-uuid");
  TempGuard guard{base};

  ProjectEngine engine;
  const ProjectResult r = engine.createProject({base, "UuidTest"});
  assert(r.success);
  assert(r.manifest.has_value());

  // A UUID v4 is 36 characters: xxxxxxxx-xxxx-4xxx-yxxx-xxxxxxxxxxxx
  const std::string& id = r.manifest->project.id;
  assert(id.size() == 36);
  assert(id[8]  == '-');
  assert(id[13] == '-');
  assert(id[14] == '4');  // version nibble
  assert(id[18] == '-');
  assert(id[23] == '-');
  // Must satisfy the manifest validation regex
  assert(engine.validateManifest(*r.manifest).isOk());
}

void testCreateProjectFailsIfAlreadyExists() {
  const fs::path base = testTempDir("create-dup");
  TempGuard guard{base};

  ProjectEngine engine;
  CreateProjectRequest req{base, "DupProject"};

  const ProjectResult first  = engine.createProject(req);
  assert(first.success);

  const ProjectResult second = engine.createProject(req);
  assert(!second.success);
  assert(second.errorCode == "PROJECT_ALREADY_EXISTS");
  assert(!second.errorMessage.empty());
}

void testCreateProjectFailsWithEmptyName() {
  ProjectEngine engine;
  const ProjectResult r = engine.createProject({fs::temp_directory_path(), ""});
  assert(!r.success);
  assert(r.errorCode == "INVALID_PROJECT_NAME");
}

void testCreateProjectFailsWithWhitespaceName() {
  ProjectEngine engine;
  const ProjectResult r = engine.createProject({fs::temp_directory_path(), "   "});
  assert(!r.success);
  assert(r.errorCode == "INVALID_PROJECT_NAME");
}

void testCreateProjectFailsWithInvalidCharsInName() {
  ProjectEngine engine;
  // Colon is forbidden in directory names on Windows.
  const ProjectResult r = engine.createProject({fs::temp_directory_path(), "Bad:Name"});
  assert(!r.success);
  assert(r.errorCode == "INVALID_PROJECT_NAME");
}

// ---------------------------------------------------------------------------
// Open project
// ---------------------------------------------------------------------------

void testOpenProjectSuccess() {
  const fs::path base = testTempDir("open-ok");
  TempGuard guard{base};

  ProjectEngine engine;
  const ProjectResult created = engine.createProject({base, "OpenTest"});
  assert(created.success);

  const ProjectResult opened = engine.openProject(created.projectPath);
  assert(opened.success);
  assert(opened.manifest.has_value());
  assert(opened.manifest->project.name == "OpenTest");
  assert(opened.manifest->project.id == created.manifest->project.id);
}

void testOpenProjectFailsIfDirectoryMissing() {
  ProjectEngine engine;
  const ProjectResult r = engine.openProject(
      fs::temp_directory_path() / "nexussim-nonexistent-abc123");
  assert(!r.success);
  assert(r.errorCode == "PROJECT_NOT_FOUND");
}

void testOpenProjectFailsIfManifestMissing() {
  const fs::path base = testTempDir("open-no-manifest");
  TempGuard guard{base};

  ProjectEngine engine;
  const ProjectResult created = engine.createProject({base, "NoManifest"});
  assert(created.success);

  // Delete manifest after creation.
  std::error_code ec;
  const auto wsResult = engine.resolveProjectPaths(created.projectPath.string());
  fs::remove(wsResult.value().manifestPath, ec);

  const ProjectResult opened = engine.openProject(created.projectPath);
  assert(!opened.success);
  assert(opened.errorCode == "MANIFEST_NOT_FOUND");
}

void testOpenProjectFailsIfManifestInvalidJson() {
  const fs::path base = testTempDir("open-bad-json");
  TempGuard guard{base};

  ProjectEngine engine;
  const ProjectResult created = engine.createProject({base, "BadJson"});
  assert(created.success);

  const auto wsResult = engine.resolveProjectPaths(created.projectPath.string());
  overwriteFile(wsResult.value().manifestPath, "{ this is not valid json !!!}");

  const ProjectResult opened = engine.openProject(created.projectPath);
  assert(!opened.success);
  assert(opened.errorCode == "MANIFEST_PARSE_FAILED");
}

void testOpenProjectFailsIfManifestMissingRequiredFields() {
  const fs::path base = testTempDir("open-missing-fields");
  TempGuard guard{base};

  ProjectEngine engine;
  const ProjectResult created = engine.createProject({base, "MissingFields"});
  assert(created.success);

  // Write a JSON object that is valid JSON but missing required fields.
  const auto wsResult = engine.resolveProjectPaths(created.projectPath.string());
  overwriteFile(wsResult.value().manifestPath, "{\"schemaVersion\": \"0.1.0\"}");

  const ProjectResult opened = engine.openProject(created.projectPath);
  assert(!opened.success);
  assert(opened.errorCode == "MANIFEST_PARSE_FAILED");
}

// ---------------------------------------------------------------------------
// Validate project
// ---------------------------------------------------------------------------

void testValidateProjectValidProject() {
  const fs::path base = testTempDir("validate-ok");
  TempGuard guard{base};

  ProjectEngine engine;
  const ProjectResult created = engine.createProject({base, "ValidProj"});
  assert(created.success);

  const ProjectValidationResult r = engine.validateProject(created.projectPath);
  assert(r.valid);
  assert(r.errors.empty());
}

void testValidateProjectCatchesMissingRoot() {
  ProjectEngine engine;
  const ProjectValidationResult r =
      engine.validateProject(fs::temp_directory_path() / "nexussim-missing-root-xyz");
  assert(!r.valid);
  assert(!r.errors.empty());
}

void testValidateProjectCatchesMissingManifest() {
  const fs::path base = testTempDir("validate-no-manifest");
  TempGuard guard{base};

  ProjectEngine engine;
  const ProjectResult created = engine.createProject({base, "NoManifestV"});
  assert(created.success);

  std::error_code ec;
  const auto wsResult = engine.resolveProjectPaths(created.projectPath.string());
  fs::remove(wsResult.value().manifestPath, ec);

  const ProjectValidationResult r = engine.validateProject(created.projectPath);
  assert(!r.valid);
  assert(!r.errors.empty());
}

void testValidateProjectCatchesMissingRequiredDirectory() {
  const fs::path base = testTempDir("validate-missing-dir");
  TempGuard guard{base};

  ProjectEngine engine;
  const ProjectResult created = engine.createProject({base, "MissingDir"});
  assert(created.success);

  // Remove the hardware directory.
  std::error_code ec;
  const auto wsResult = engine.resolveProjectPaths(created.projectPath.string());
  fs::remove_all(wsResult.value().hardwareDir, ec);

  const ProjectValidationResult r = engine.validateProject(created.projectPath);
  // Missing directories are warnings, not errors.
  assert(r.valid);
  assert(!r.warnings.empty());
  // At least "hardware" warning present.
  bool foundHw = false;
  for (const auto& w : r.warnings) {
    if (w.find("hardware") != std::string::npos) {
      foundHw = true;
      break;
    }
  }
  assert(foundHw);
}

void testValidateProjectCatchesMissingWorkspaceFile() {
  const fs::path base = testTempDir("validate-missing-file");
  TempGuard guard{base};

  ProjectEngine engine;
  const ProjectResult created = engine.createProject({base, "MissingFile"});
  assert(created.success);

  std::error_code ec;
  const auto wsResult = engine.resolveProjectPaths(created.projectPath.string());
  fs::remove(wsResult.value().topologyPath, ec);

  const ProjectValidationResult r = engine.validateProject(created.projectPath);
  // Missing workspace files are warnings.
  assert(r.valid);
  assert(!r.warnings.empty());
  bool foundTopo = false;
  for (const auto& w : r.warnings) {
    if (w.find("topology") != std::string::npos) {
      foundTopo = true;
      break;
    }
  }
  assert(foundTopo);
}

void testValidateProjectCatchesInvalidJsonInWorkspaceFile() {
  const fs::path base = testTempDir("validate-bad-ws-json");
  TempGuard guard{base};

  ProjectEngine engine;
  const ProjectResult created = engine.createProject({base, "BadWsJson"});
  assert(created.success);

  const auto wsResult = engine.resolveProjectPaths(created.projectPath.string());
  overwriteFile(wsResult.value().runtimePath, "not json at all");

  const ProjectValidationResult r = engine.validateProject(created.projectPath);
  assert(!r.valid);
  assert(!r.errors.empty());
  bool foundRuntime = false;
  for (const auto& e : r.errors) {
    if (e.find("runtime") != std::string::npos) {
      foundRuntime = true;
      break;
    }
  }
  assert(foundRuntime);
}

void testValidateProjectCatchesInvalidManifestJson() {
  const fs::path base = testTempDir("validate-bad-manifest-json");
  TempGuard guard{base};

  ProjectEngine engine;
  const ProjectResult created = engine.createProject({base, "BadManifestJson"});
  assert(created.success);

  const auto wsResult = engine.resolveProjectPaths(created.projectPath.string());
  overwriteFile(wsResult.value().manifestPath, "{corrupted");

  const ProjectValidationResult r = engine.validateProject(created.projectPath);
  assert(!r.valid);
  assert(!r.errors.empty());
}

// ---------------------------------------------------------------------------
// Save project
// ---------------------------------------------------------------------------

void testSaveProjectUpdatesModifiedAt() {
  const fs::path base = testTempDir("save-modified");
  TempGuard guard{base};

  ProjectEngine engine;
  const ProjectResult created = engine.createProject({base, "SaveTest"});
  assert(created.success);

  const auto wsResult = engine.resolveProjectPaths(created.projectPath.string());
  assert(wsResult.isOk());

  // Wait briefly so the clock advances.
  std::this_thread::sleep_for(std::chrono::milliseconds(5));

  ProjectManifest manifest = *created.manifest;
  const std::string originalModifiedAt = manifest.project.modifiedAt;

  const auto saveResult = engine.saveProject(wsResult.value(), manifest);
  assert(saveResult.isOk());
  assert(manifest.project.modifiedAt != originalModifiedAt);
}

void testSaveProjectPersistsToDisk() {
  const fs::path base = testTempDir("save-persist");
  TempGuard guard{base};

  ProjectEngine engine;
  const ProjectResult created = engine.createProject({base, "PersistTest"});
  assert(created.success);

  const auto wsResult = engine.resolveProjectPaths(created.projectPath.string());
  assert(wsResult.isOk());

  ProjectManifest manifest = *created.manifest;
  manifest.project.description = "Updated description";

  std::this_thread::sleep_for(std::chrono::milliseconds(5));
  const auto saveResult = engine.saveProject(wsResult.value(), manifest);
  assert(saveResult.isOk());

  // Re-open and verify the description was persisted.
  const ProjectResult reopened = engine.openProject(created.projectPath);
  assert(reopened.success);
  assert(reopened.manifest.has_value());
  assert(reopened.manifest->project.description == "Updated description");
}

void testSaveProjectFailsOnInvalidManifest() {
  const fs::path base = testTempDir("save-invalid");
  TempGuard guard{base};

  ProjectEngine engine;
  const ProjectResult created = engine.createProject({base, "InvalidSave"});
  assert(created.success);

  const auto wsResult = engine.resolveProjectPaths(created.projectPath.string());
  assert(wsResult.isOk());

  ProjectManifest manifest = *created.manifest;
  manifest.project.name = "";  // Empty name is invalid.

  const auto saveResult = engine.saveProject(wsResult.value(), manifest);
  assert(saveResult.isErr());
}

} // namespace

int main() {
  // Create
  testCreateProjectSuccess();
  testCreateProjectAllDirectoriesExist();
  testCreateProjectAllWorkspaceFilesExist();
  testCreateProjectManifestHasRequiredFields();
  testCreateProjectGeneratesUuidId();
  testCreateProjectFailsIfAlreadyExists();
  testCreateProjectFailsWithEmptyName();
  testCreateProjectFailsWithWhitespaceName();
  testCreateProjectFailsWithInvalidCharsInName();

  // Open
  testOpenProjectSuccess();
  testOpenProjectFailsIfDirectoryMissing();
  testOpenProjectFailsIfManifestMissing();
  testOpenProjectFailsIfManifestInvalidJson();
  testOpenProjectFailsIfManifestMissingRequiredFields();

  // Validate
  testValidateProjectValidProject();
  testValidateProjectCatchesMissingRoot();
  testValidateProjectCatchesMissingManifest();
  testValidateProjectCatchesMissingRequiredDirectory();
  testValidateProjectCatchesMissingWorkspaceFile();
  testValidateProjectCatchesInvalidJsonInWorkspaceFile();
  testValidateProjectCatchesInvalidManifestJson();

  // Save
  testSaveProjectUpdatesModifiedAt();
  testSaveProjectPersistsToDisk();
  testSaveProjectFailsOnInvalidManifest();

  return 0;
}
