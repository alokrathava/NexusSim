#include <nexussim/importexport/ImportExportEngine.hpp>
#include <nexussim/version.hpp>

#include <nexussim/diagnostics/DiagnosticsEngine.hpp>
#include <nexussim/diagnostics/Diagnostic.hpp>
#include <nexussim/project/ProjectEngine.hpp>
#include <nexussim/registry/ComponentRegistryEngine.hpp>

#include <nlohmann/json.hpp>

#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

namespace nexussim::importexport {

namespace fs = std::filesystem;
using json   = nlohmann::json;

// ── Helpers ───────────────────────────────────────────────────────────────────

namespace {

constexpr const char* kArchiveManifestName = "nexussim-archive.json";
constexpr const char* kArchiveVersion      = "0.1.0";

// Subdirectories that belong to a project workspace and must be copied.
constexpr const char* kProjectDirs[] = {
    "hardware", "physical", "simulation", "firmware",
    "components", "plugins", "assets"
};

// The root-level project manifest file.
constexpr const char* kProjectManifest = "nexus.project.json";

} // namespace

// ── Public API ────────────────────────────────────────────────────────────────

std::string        ImportExportEngine::name()   const { return "ImportExportEngine"; }
core::EngineStatus ImportExportEngine::status() const {
    return {name(), core::EngineState::Ready, "0.1.0",
            "Project archive import/export and report generation engine"};
}

// ── exportProjectArchive ──────────────────────────────────────────────────────

ExportResult ImportExportEngine::exportProjectArchive(
    const ExportProjectRequest& request)
{
    const fs::path& src = request.sourceProjectPath;
    const fs::path& dst = request.targetPath;

    if (src.empty()) {
        return ExportResult::err("importexport.invalid_source",
                                  "Source project path is empty.");
    }
    if (dst.empty()) {
        return ExportResult::err("importexport.invalid_target",
                                  "Target archive path is empty.");
    }

    // Validate the source project using ProjectEngine.
    {
        project::ProjectEngine pe;
        const auto vr = pe.validateProject(src);
        if (!vr.valid) {
            std::string msg = "Source project is invalid: " + src.string();
            if (!vr.errors.empty()) {
                msg += " — " + vr.errors.front();
            }
            return ExportResult::err("importexport.invalid_project", msg);
        }
    }

    // Read the project manifest to extract name and id.
    std::string projectName;
    std::string projectId;
    {
        const fs::path manifestPath = src / kProjectManifest;
        std::ifstream f(manifestPath);
        if (!f.is_open()) {
            return ExportResult::err("importexport.manifest_read_failed",
                                      "Cannot open: " + manifestPath.string());
        }
        try {
            const auto j = json::parse(f);
            projectName = j.value("project", json::object()).value("name", "");
            projectId   = j.value("project", json::object()).value("id",   "");
        } catch (...) {
            return ExportResult::err("importexport.manifest_parse_failed",
                                      "Cannot parse: " + manifestPath.string());
        }
    }

    // Target existence check.
    std::error_code ec;
    if (fs::exists(dst, ec)) {
        if (!request.overwriteIfExists) {
            return ExportResult::err(
                "importexport.target_exists",
                "Target archive already exists (use overwrite flag): " + dst.string());
        }
        fs::remove_all(dst, ec);
        if (ec) {
            return ExportResult::err("importexport.remove_failed",
                                      "Cannot remove existing target: " + dst.string() +
                                      " — " + ec.message());
        }
    }

    // Create archive root directory.
    fs::create_directories(dst, ec);
    if (ec) {
        return ExportResult::err("importexport.mkdir_failed",
                                  "Cannot create archive directory: " + dst.string() +
                                  " — " + ec.message());
    }

    // Write archive manifest.
    const auto mfResult = writeArchiveManifest(dst, projectName, projectId);
    if (mfResult.isErr()) {
        fs::remove_all(dst, ec);
        return ExportResult::err(mfResult.error().code, mfResult.error().message);
    }

    std::size_t totalFiles = 0;

    // Copy nexus.project.json.
    const fs::path srcManifest = src / kProjectManifest;
    const fs::path dstManifest = dst / kProjectManifest;
    fs::copy_file(srcManifest, dstManifest, fs::copy_options::overwrite_existing, ec);
    if (ec) {
        fs::remove_all(dst, ec);
        return ExportResult::err("importexport.copy_failed",
                                  "Cannot copy project manifest: " + ec.message());
    }
    ++totalFiles;

    // Collect excluded directory names.
    std::vector<std::string> excludeNames;
    if (request.excludeCache) {
        excludeNames.push_back(".nexussim");
    }
    if (request.excludeLogs) {
        excludeNames.push_back("logs");
    }

    // Copy each project subdirectory.
    for (const char* dirName : kProjectDirs) {
        const fs::path srcDir = src / dirName;
        const fs::path dstDir = dst / dirName;

        if (!fs::exists(srcDir, ec)) {
            continue;  // optional dirs may not exist yet
        }

        const auto copyResult = copyDirectorySafe(srcDir, dstDir, excludeNames);
        if (copyResult.isErr()) {
            fs::remove_all(dst, ec);
            return ExportResult::err(copyResult.error().code,
                                      copyResult.error().message);
        }
        totalFiles += copyResult.value();
    }

    return ExportResult::ok(dst, totalFiles);
}

// ── importProjectArchive ──────────────────────────────────────────────────────

ImportResult ImportExportEngine::importProjectArchive(
    const ImportProjectRequest& request)
{
    const fs::path& archivePath    = request.archivePath;
    const fs::path& targetParentDir = request.targetParentDir;

    if (archivePath.empty()) {
        return ImportResult::err("importexport.invalid_archive",
                                  "Archive path is empty.");
    }
    if (targetParentDir.empty()) {
        return ImportResult::err("importexport.invalid_target_parent",
                                  "Target parent directory is empty.");
    }

    std::error_code ec;
    if (!fs::exists(archivePath, ec) || !fs::is_directory(archivePath, ec)) {
        return ImportResult::err("importexport.archive_not_found",
                                  "Archive directory does not exist: " +
                                  archivePath.string());
    }

    // Validate archive manifest and extract project name.
    const auto mfResult = readArchiveManifest(archivePath);
    if (mfResult.isErr()) {
        return ImportResult::err(mfResult.error().code, mfResult.error().message);
    }
    std::string projectName = mfResult.value();

    // Validate the project manifest inside the archive.
    {
        const fs::path archiveManifest = archivePath / kProjectManifest;
        if (!fs::exists(archiveManifest, ec)) {
            return ImportResult::err("importexport.archive_missing_manifest",
                                      "Archive does not contain " +
                                      std::string(kProjectManifest));
        }
        std::ifstream f(archiveManifest);
        if (f.is_open()) {
            try {
                const auto j = json::parse(f);
                // Prefer the manifest's project.name for the target directory.
                const std::string mn = j.value("project", json::object()).value("name", "");
                if (!mn.empty()) {
                    projectName = mn;
                }
            } catch (...) {
                return ImportResult::err(
                    "importexport.archive_manifest_invalid",
                    "Cannot parse " + std::string(kProjectManifest) +
                    " inside archive.");
            }
        }
    }

    // Sanitize the project name so it's a valid directory name.
    {
        project::ProjectEngine pe;
        projectName = project::ProjectEngine::sanitizeProjectName(projectName);
    }
    if (projectName.empty()) {
        return ImportResult::err("importexport.invalid_project_name",
                                  "Project name in archive is empty or invalid.");
    }

    const fs::path targetPath = targetParentDir / projectName;

    // Target existence check.
    if (fs::exists(targetPath, ec)) {
        if (!request.overwriteIfExists) {
            return ImportResult::err(
                "importexport.target_exists",
                "Target directory already exists (use overwrite flag): " +
                targetPath.string());
        }
        fs::remove_all(targetPath, ec);
        if (ec) {
            return ImportResult::err("importexport.remove_failed",
                                      "Cannot remove existing target: " +
                                      targetPath.string() + " — " + ec.message());
        }
    }

    fs::create_directories(targetPath, ec);
    if (ec) {
        return ImportResult::err("importexport.mkdir_failed",
                                  "Cannot create target directory: " +
                                  targetPath.string() + " — " + ec.message());
    }

    std::size_t totalFiles = 0;

    // Copy nexus.project.json.
    const fs::path srcManifest = archivePath / kProjectManifest;
    const fs::path dstManifest = targetPath  / kProjectManifest;
    fs::copy_file(srcManifest, dstManifest, fs::copy_options::overwrite_existing, ec);
    if (ec) {
        rollbackImport(targetPath);
        return ImportResult::err("importexport.copy_failed",
                                  "Cannot copy project manifest: " + ec.message());
    }
    ++totalFiles;

    // Copy each project subdirectory, enforcing path traversal safety.
    for (const char* dirName : kProjectDirs) {
        const fs::path srcDir = archivePath / dirName;
        const fs::path dstDir = targetPath  / dirName;

        if (!fs::exists(srcDir, ec)) {
            continue;
        }

        // Path traversal check for the directory name itself.
        if (!isPathSafe(archivePath, srcDir)) {
            rollbackImport(targetPath);
            return ImportResult::err(
                "importexport.path_traversal",
                "Archive entry escapes archive root: " + srcDir.string());
        }

        const auto copyResult = copyDirectorySafe(srcDir, dstDir, {});
        if (copyResult.isErr()) {
            rollbackImport(targetPath);
            return ImportResult::err(copyResult.error().code,
                                      copyResult.error().message);
        }
        totalFiles += copyResult.value();
    }

    return ImportResult::ok(targetPath, totalFiles);
}

// ── exportDiagnosticsJson ─────────────────────────────────────────────────────

ExportResult ImportExportEngine::exportDiagnosticsJson(
    const ExportDiagnosticsRequest& request)
{
    if (request.sourceProjectPath.empty()) {
        return ExportResult::err("importexport.invalid_source",
                                  "Source project path is empty.");
    }
    if (request.targetJsonPath.empty()) {
        return ExportResult::err("importexport.invalid_target",
                                  "Target JSON path is empty.");
    }

    std::error_code ec;
    if (fs::exists(request.targetJsonPath, ec) && !request.overwriteIfExists) {
        return ExportResult::err(
            "importexport.target_exists",
            "Target file already exists (use overwrite flag): " +
            request.targetJsonPath.string());
    }

    diagnostics::DiagnosticsEngine diagEngine;
    const auto lr = diagEngine.loadProject(request.sourceProjectPath);
    if (!lr.success) {
        return ExportResult::err("importexport.load_failed",
                                  "Cannot load diagnostics [" + lr.errorCode +
                                  "]: " + lr.errorMessage);
    }

    // Serialize diagnostics to JSON.
    json root;
    root["schemaVersion"] = "0.1.0";
    root["exportedAt"]    = nowIso8601();
    root["projectPath"]   = request.sourceProjectPath.string();
    root["summary"]["total"]    = diagEngine.count();
    root["summary"]["errors"]   = diagEngine.countBySeverity(diagnostics::DiagnosticSeverity::Error);
    root["summary"]["warnings"] = diagEngine.countBySeverity(diagnostics::DiagnosticSeverity::Warning);

    json diagArray = json::array();
    for (const auto& d : diagEngine.listAll()) {
        json entry;
        entry["id"]           = d.id;
        entry["severity"]     = diagnostics::diagnosticSeverityToString(d.severity);
        entry["category"]     = diagnostics::diagnosticCategoryToString(d.category);
        entry["message"]      = d.message;
        entry["reason"]       = d.reason;
        entry["suggestedFix"] = d.suggestedFix;
        entry["ruleId"]       = d.ruleId;
        entry["sourceEngine"] = d.sourceEngine;
        entry["createdAt"]    = d.createdAt;
        entry["affectedNodes"] = d.affectedNodes;
        diagArray.push_back(std::move(entry));
    }
    root["diagnostics"] = std::move(diagArray);

    // Ensure parent directory exists.
    const fs::path parentDir = request.targetJsonPath.parent_path();
    if (!parentDir.empty()) {
        fs::create_directories(parentDir, ec);
    }

    std::ofstream out(request.targetJsonPath);
    if (!out.is_open()) {
        return ExportResult::err(
            "importexport.write_failed",
            "Cannot write diagnostics to: " + request.targetJsonPath.string());
    }
    out << root.dump(2);
    if (!out.good()) {
        return ExportResult::err(
            "importexport.write_failed",
            "Write error for: " + request.targetJsonPath.string());
    }

    return ExportResult::ok(request.targetJsonPath, 1);
}

// ── exportComponentRegistryJson ───────────────────────────────────────────────

ExportResult ImportExportEngine::exportComponentRegistryJson(
    const ExportComponentsRequest& request)
{
    if (request.targetJsonPath.empty()) {
        return ExportResult::err("importexport.invalid_target",
                                  "Target JSON path is empty.");
    }

    std::error_code ec;
    if (fs::exists(request.targetJsonPath, ec) && !request.overwriteIfExists) {
        return ExportResult::err(
            "importexport.target_exists",
            "Target file already exists (use overwrite flag): " +
            request.targetJsonPath.string());
    }

    registry::ComponentRegistryEngine regEngine;

    const fs::path registryPath =
        request.registryPath.empty() ? findDefaultRegistry()
                                      : request.registryPath;

    if (!registryPath.empty()) {
        const auto lr = regEngine.loadFromFile(registryPath);
        if (!lr.success) {
            return ExportResult::err(
                "importexport.registry_load_failed",
                "Cannot load registry [" + lr.errorCode + "]: " + lr.errorMessage);
        }
    }

    // Serialize component list to JSON.
    json root;
    root["schemaVersion"] = "0.1.0";
    root["exportedAt"]    = nowIso8601();
    root["componentCount"] = regEngine.componentCount();

    json compArray = json::array();
    for (const auto& c : regEngine.listAllComponents()) {
        json entry;
        entry["id"]              = c.id;
        entry["name"]            = c.name;
        entry["category"]        = c.category;
        entry["description"]     = c.description;
        entry["simulationLevel"] = c.simulationLevel;
        entry["validationStatus"] = c.validationStatus;
        entry["tags"]            = c.tags;

        json pinsArr = json::array();
        for (const auto& p : c.pins) {
            json pin;
            pin["id"]         = p.id;
            pin["name"]       = p.name;
            pin["type"]       = p.type;
            pin["voltage"]    = p.voltage;
            pin["maxCurrent"] = p.maxCurrent;
            pinsArr.push_back(std::move(pin));
        }
        entry["pins"] = std::move(pinsArr);

        json elec;
        elec["operatingVoltage"]  = c.electrical.operatingVoltage;
        elec["maxCurrent"]        = c.electrical.maxCurrent;
        elec["powerConsumption"]  = c.electrical.powerConsumption;
        entry["electrical"]       = std::move(elec);

        compArray.push_back(std::move(entry));
    }
    root["components"] = std::move(compArray);

    // Ensure parent directory exists.
    const fs::path parentDir = request.targetJsonPath.parent_path();
    if (!parentDir.empty()) {
        fs::create_directories(parentDir, ec);
    }

    std::ofstream out(request.targetJsonPath);
    if (!out.is_open()) {
        return ExportResult::err(
            "importexport.write_failed",
            "Cannot write component registry to: " + request.targetJsonPath.string());
    }
    out << root.dump(2);
    if (!out.good()) {
        return ExportResult::err(
            "importexport.write_failed",
            "Write error for: " + request.targetJsonPath.string());
    }

    return ExportResult::ok(request.targetJsonPath, 1);
}

// ── Private helpers ───────────────────────────────────────────────────────────

bool ImportExportEngine::isPathSafe(const fs::path& base,
                                     const fs::path& candidate)
{
    // Lexically normalize both paths and verify candidate starts with base.
    const fs::path normalBase = base.lexically_normal();
    const fs::path normalCand = candidate.lexically_normal();

    // mismatch() checks prefix component by component.
    auto [b, c] = std::mismatch(normalBase.begin(), normalBase.end(),
                                 normalCand.begin(), normalCand.end());
    return b == normalBase.end();
}

core::Result<std::size_t> ImportExportEngine::copyDirectorySafe(
    const fs::path& srcDir,
    const fs::path& dstDir,
    const std::vector<std::string>& excludeNames)
{
    std::error_code ec;
    std::size_t count = 0;

    fs::create_directories(dstDir, ec);
    if (ec) {
        return core::Result<std::size_t>::err(
            "importexport.mkdir_failed",
            "Cannot create directory: " + dstDir.string() + " — " + ec.message());
    }

    for (const auto& entry : fs::recursive_directory_iterator(srcDir, ec)) {
        if (ec) break;

        // Check if this entry is inside an excluded directory.
        bool excluded = false;
        for (auto it = entry.path().begin(); it != entry.path().end(); ++it) {
            const std::string part = it->string();
            for (const auto& name : excludeNames) {
                if (part == name) {
                    excluded = true;
                    break;
                }
            }
            if (excluded) break;
        }
        if (excluded) continue;

        // Path traversal guard: the source entry must remain inside srcDir.
        if (!isPathSafe(srcDir, entry.path())) {
            return core::Result<std::size_t>::err(
                "importexport.path_traversal",
                "Archive entry escapes source root: " + entry.path().string());
        }

        // Compute the relative path from the source root.
        const fs::path rel = entry.path().lexically_relative(srcDir);
        const fs::path dst = dstDir / rel;

        // Another traversal check: destination must remain inside dstDir.
        if (!isPathSafe(dstDir, dst)) {
            return core::Result<std::size_t>::err(
                "importexport.path_traversal",
                "Destination entry escapes target root: " + dst.string());
        }

        if (entry.is_directory()) {
            fs::create_directories(dst, ec);
            if (ec) {
                return core::Result<std::size_t>::err(
                    "importexport.mkdir_failed",
                    "Cannot create directory: " + dst.string() + " — " + ec.message());
            }
        } else if (entry.is_regular_file()) {
            fs::copy_file(entry.path(), dst, fs::copy_options::overwrite_existing, ec);
            if (ec) {
                return core::Result<std::size_t>::err(
                    "importexport.copy_failed",
                    "Cannot copy: " + entry.path().string() + " — " + ec.message());
            }
            ++count;
        }
    }

    return core::Result<std::size_t>::ok(count);
}

core::Result<bool> ImportExportEngine::writeArchiveManifest(
    const fs::path& archiveRoot,
    const std::string& projectName,
    const std::string& projectId)
{
    json manifest;
    manifest["archiveVersion"] = kArchiveVersion;
    manifest["projectName"]    = projectName;
    manifest["projectId"]      = projectId;
    manifest["exportedAt"]     = nowIso8601();
    manifest["generator"]      = "nexussim-import-export-engine";
    manifest["generatorVersion"] = nexussim::VERSION;

    const fs::path manifestPath = archiveRoot / kArchiveManifestName;
    std::ofstream out(manifestPath);
    if (!out.is_open()) {
        return core::Result<bool>::err(
            "importexport.manifest_write_failed",
            "Cannot write archive manifest: " + manifestPath.string());
    }
    out << manifest.dump(2);
    if (!out.good()) {
        return core::Result<bool>::err(
            "importexport.manifest_write_failed",
            "Write error for archive manifest: " + manifestPath.string());
    }
    return core::Result<bool>::ok(true);
}

core::Result<std::string> ImportExportEngine::readArchiveManifest(
    const fs::path& archiveRoot)
{
    const fs::path manifestPath = archiveRoot / kArchiveManifestName;
    std::error_code ec;

    if (!fs::exists(manifestPath, ec)) {
        return core::Result<std::string>::err(
            "importexport.not_an_archive",
            "Not a NexusSim archive — missing " + std::string(kArchiveManifestName) +
            " in: " + archiveRoot.string());
    }

    std::ifstream f(manifestPath);
    if (!f.is_open()) {
        return core::Result<std::string>::err(
            "importexport.manifest_read_failed",
            "Cannot open archive manifest: " + manifestPath.string());
    }

    json manifest;
    try {
        manifest = json::parse(f);
    } catch (const std::exception& ex) {
        return core::Result<std::string>::err(
            "importexport.manifest_parse_failed",
            "Cannot parse archive manifest: " + std::string(ex.what()));
    }

    // Verify required fields.
    if (!manifest.contains("archiveVersion") || !manifest.contains("projectName")) {
        return core::Result<std::string>::err(
            "importexport.manifest_invalid",
            "Archive manifest is missing required fields (archiveVersion, projectName).");
    }

    const std::string projectName = manifest["projectName"].get<std::string>();
    if (projectName.empty()) {
        return core::Result<std::string>::err(
            "importexport.manifest_invalid",
            "Archive manifest projectName is empty.");
    }

    return core::Result<std::string>::ok(projectName);
}

void ImportExportEngine::rollbackImport(const fs::path& targetPath) noexcept {
    std::error_code ec;
    std::filesystem::remove_all(targetPath, ec);
}

std::filesystem::path ImportExportEngine::findDefaultRegistry() {
    for (const char* rel : {
             "registry/components/builtin-components.json",
             "../registry/components/builtin-components.json",
             "../../registry/components/builtin-components.json",
         }) {
        std::error_code ec;
        if (std::filesystem::exists(rel, ec)) {
            return std::filesystem::path(rel);
        }
    }
    return {};
}

std::string ImportExportEngine::nowIso8601() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#if defined(_WIN32)
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &tm);
    return buf;
}

} // namespace nexussim::importexport
