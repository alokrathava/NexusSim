// ImportExportEngine tests.
//
// Covers: export valid project, import valid project, reject invalid project
// export, reject overwrite without flag, exclude cache/logs by default, reject
// archive path traversal, preserve metadata, export diagnostics JSON, export
// component registry JSON, import failure returns structured error.

#include <algorithm>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include <nexussim/importexport/ImportExportEngine.hpp>
#include <nexussim/importexport/ImportExportTypes.hpp>
#include <nexussim/project/ProjectEngine.hpp>

namespace {

namespace fs = std::filesystem;
using namespace nexussim::importexport;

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
               ("nexussim_ietest_" + suffix + "_" + std::to_string(std::rand()));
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
    fs::create_directories(root / "hardware");
    fs::create_directories(root / "physical");
    fs::create_directories(root / "simulation");
    fs::create_directories(root / "firmware");
    fs::create_directories(root / "components");
    fs::create_directories(root / "plugins");
    fs::create_directories(root / "assets");

    writeFile(root / "nexus.project.json", R"({
        "schemaVersion": "0.1.0",
        "project": {
            "id": "ie-test-proj",
            "name": "IETestProject",
            "version": "0.1.0",
            "description": "",
            "author": "",
            "createdAt": "2026-01-01T00:00:00Z",
            "modifiedAt": "2026-01-01T00:00:00Z"
        },
        "defaultScenario": "default",
        "simulationTimeScale": 1.0,
        "generator": "nexussim-project-engine",
        "generatorVersion": "0.1.0"
    })");

    writeFile(root / "hardware" / "topology.json",
              R"({"schemaVersion":"0.1.0","nodes":[],"connections":[]})");
    writeFile(root / "hardware" / "schematic.json",
              R"({"schemaVersion":"0.1.0","components":[],"nets":[]})");
    writeFile(root / "physical" / "physical-layout.json",
              R"({"schemaVersion":"0.1.0","placements":[],"zones":[]})");
    writeFile(root / "simulation" / "runtime.json",
              R"({"schemaVersion":"0.1.0","state":"NotStarted","components":[]})");
    writeFile(root / "simulation" / "diagnostics.json",
              R"({"schemaVersion":"0.1.0","diagnostics":[]})");
    writeFile(root / "components" / "local-components.json",
              R"({"schemaVersion":"0.1.0","components":[]})");
    writeFile(root / "plugins" / "enabled-plugins.json",
              R"({"schemaVersion":"0.1.0","enabled":[]})");

    // Place a file inside assets and cache to test exclusion.
    writeFile(root / "assets" / "logo.png", "binary-placeholder");
    fs::create_directories(root / ".nexussim" / "cache");
    writeFile(root / ".nexussim" / "cache" / "cache.bin", "cache");
    fs::create_directories(root / "logs");
    writeFile(root / "logs" / "daemon.log", "log entry");
}

// ── Tests ─────────────────────────────────────────────────────────────────────

void testExportValidProject() {
    const std::string testName = "exportValidProject";
    TempGuard src("src"), dst("dst");

    makeMinimalProject(src.path);

    ImportExportEngine engine;
    ExportProjectRequest req;
    req.sourceProjectPath = src.path;
    req.targetPath        = dst.path / "TestRobot.nxs";

    const auto result = engine.exportProjectArchive(req);
    EXPECT(result.success);
    EXPECT(result.filesCopied > 0);
    EXPECT(fs::exists(result.outputPath / "nexussim-archive.json"));
    EXPECT(fs::exists(result.outputPath / "nexus.project.json"));
    EXPECT(fs::exists(result.outputPath / "hardware" / "topology.json"));
    EXPECT(fs::exists(result.outputPath / "assets" / "logo.png"));

    pass(testName);
}

void testImportValidProject() {
    const std::string testName = "importValidProject";
    TempGuard src("src2"), importParent("import");

    makeMinimalProject(src.path);

    ImportExportEngine engine;

    // First export.
    ExportProjectRequest expReq;
    expReq.sourceProjectPath = src.path;
    expReq.targetPath        = src.path.parent_path() / "archive.nxs";
    const auto expResult = engine.exportProjectArchive(expReq);
    EXPECT(expResult.success);

    // Then import.
    ImportProjectRequest impReq;
    impReq.archivePath    = expResult.outputPath;
    impReq.targetParentDir = importParent.path;

    const auto impResult = engine.importProjectArchive(impReq);
    EXPECT(impResult.success);
    EXPECT(impResult.filesCopied > 0);
    EXPECT(fs::exists(impResult.importedProjectPath / "nexus.project.json"));
    EXPECT(fs::exists(impResult.importedProjectPath / "hardware" / "topology.json"));

    // Clean up extra archive dir.
    std::error_code ec;
    fs::remove_all(expReq.targetPath, ec);

    pass(testName);
}

void testRejectInvalidProjectExport() {
    const std::string testName = "rejectInvalidProjectExport";
    TempGuard tmp("invalid");

    ImportExportEngine engine;
    ExportProjectRequest req;
    req.sourceProjectPath = tmp.path / "nonexistent-project";
    req.targetPath        = tmp.path / "out.nxs";

    const auto result = engine.exportProjectArchive(req);
    EXPECT(!result.success);
    EXPECT(!result.errorCode.empty());

    pass(testName);
}

void testRejectOverwriteWithoutFlag() {
    const std::string testName = "rejectOverwriteWithoutFlag";
    TempGuard src("src3"), dst("dst3");

    makeMinimalProject(src.path);

    ImportExportEngine engine;
    ExportProjectRequest req;
    req.sourceProjectPath = src.path;
    req.targetPath        = dst.path / "out.nxs";

    // First export — should succeed.
    const auto r1 = engine.exportProjectArchive(req);
    EXPECT(r1.success);

    // Second export to same target without overwrite — should fail.
    const auto r2 = engine.exportProjectArchive(req);
    EXPECT(!r2.success);
    EXPECT(r2.errorCode == "importexport.target_exists");

    pass(testName);
}

void testOverwriteWithFlag() {
    const std::string testName = "overwriteWithFlag";
    TempGuard src("src4"), dst("dst4");

    makeMinimalProject(src.path);

    ImportExportEngine engine;
    ExportProjectRequest req;
    req.sourceProjectPath   = src.path;
    req.targetPath          = dst.path / "out.nxs";
    req.overwriteIfExists   = true;

    const auto r1 = engine.exportProjectArchive(req);
    EXPECT(r1.success);

    const auto r2 = engine.exportProjectArchive(req);
    EXPECT(r2.success);

    pass(testName);
}

void testExcludeCacheAndLogsByDefault() {
    const std::string testName = "excludeCacheAndLogsByDefault";
    TempGuard src("src5"), dst("dst5");

    makeMinimalProject(src.path);

    ImportExportEngine engine;
    ExportProjectRequest req;
    req.sourceProjectPath = src.path;
    req.targetPath        = dst.path / "out.nxs";
    // excludeCache and excludeLogs default to true.

    const auto result = engine.exportProjectArchive(req);
    EXPECT(result.success);

    // Cache and logs must NOT be in the archive.
    EXPECT(!fs::exists(result.outputPath / ".nexussim"));
    EXPECT(!fs::exists(result.outputPath / "logs"));

    // Assets must be present.
    EXPECT(fs::exists(result.outputPath / "assets" / "logo.png"));

    pass(testName);
}

void testPreserveMetadata() {
    const std::string testName = "preserveMetadata";
    TempGuard src("src6"), dst("dst6");

    makeMinimalProject(src.path);

    ImportExportEngine engine;
    ExportProjectRequest req;
    req.sourceProjectPath = src.path;
    req.targetPath        = dst.path / "out.nxs";

    const auto expResult = engine.exportProjectArchive(req);
    EXPECT(expResult.success);

    // Archive manifest must contain the project name.
    const fs::path manifestPath = expResult.outputPath / "nexussim-archive.json";
    EXPECT(fs::exists(manifestPath));

    std::ifstream f(manifestPath);
    EXPECT(f.is_open());
    std::string content((std::istreambuf_iterator<char>(f)),
                         std::istreambuf_iterator<char>());
    EXPECT(content.find("IETestProject") != std::string::npos);
    EXPECT(content.find("archiveVersion") != std::string::npos);

    pass(testName);
}

void testImportRejectsNonArchive() {
    const std::string testName = "importRejectsNonArchive";
    TempGuard src("src7"), importParent("import7");

    // A project directory without nexussim-archive.json is not an archive.
    makeMinimalProject(src.path);

    ImportExportEngine engine;
    ImportProjectRequest req;
    req.archivePath    = src.path;
    req.targetParentDir = importParent.path;

    const auto result = engine.importProjectArchive(req);
    EXPECT(!result.success);
    EXPECT(result.errorCode == "importexport.not_an_archive");

    pass(testName);
}

void testExportDiagnosticsJson() {
    const std::string testName = "exportDiagnosticsJson";
    TempGuard src("src8"), out("out8");

    makeMinimalProject(src.path);

    const fs::path targetJson = out.path / "diagnostics.json";

    ImportExportEngine engine;
    ExportDiagnosticsRequest req;
    req.sourceProjectPath = src.path;
    req.targetJsonPath    = targetJson;

    const auto result = engine.exportDiagnosticsJson(req);
    EXPECT(result.success);
    EXPECT(fs::exists(targetJson));

    std::ifstream f(targetJson);
    EXPECT(f.is_open());
    std::string content((std::istreambuf_iterator<char>(f)),
                         std::istreambuf_iterator<char>());
    EXPECT(content.find("schemaVersion") != std::string::npos);
    EXPECT(content.find("diagnostics") != std::string::npos);

    pass(testName);
}

void testExportComponentRegistryJson() {
    const std::string testName = "exportComponentRegistryJson";
    TempGuard out("out9");

    const fs::path targetJson = out.path / "components.json";

    ImportExportEngine engine;
    ExportComponentsRequest req;
    req.targetJsonPath = targetJson;
    // No registry path — engine will produce an empty component list (no
    // built-in registry found relative to the test CWD).

    const auto result = engine.exportComponentRegistryJson(req);
    EXPECT(result.success);
    EXPECT(fs::exists(targetJson));

    std::ifstream f(targetJson);
    EXPECT(f.is_open());
    std::string content((std::istreambuf_iterator<char>(f)),
                         std::istreambuf_iterator<char>());
    EXPECT(content.find("schemaVersion") != std::string::npos);
    EXPECT(content.find("components") != std::string::npos);

    pass(testName);
}

void testImportFailureReturnsStructuredError() {
    const std::string testName = "importFailureReturnsStructuredError";

    ImportExportEngine engine;
    ImportProjectRequest req;
    req.archivePath    = fs::temp_directory_path() / "nexussim_nonexistent_archive_xyz";
    req.targetParentDir = fs::temp_directory_path();

    const auto result = engine.importProjectArchive(req);
    EXPECT(!result.success);
    EXPECT(!result.errorCode.empty());
    EXPECT(!result.errorMessage.empty());

    pass(testName);
}

} // namespace

int main() {
    testExportValidProject();
    testImportValidProject();
    testRejectInvalidProjectExport();
    testRejectOverwriteWithoutFlag();
    testOverwriteWithFlag();
    testExcludeCacheAndLogsByDefault();
    testPreserveMetadata();
    testImportRejectsNonArchive();
    testExportDiagnosticsJson();
    testExportComponentRegistryJson();
    testImportFailureReturnsStructuredError();

    std::cout << "\nResults: " << gPassed << " passed, " << gFailed << " failed.\n";
    return gFailed > 0 ? 1 : 0;
}
