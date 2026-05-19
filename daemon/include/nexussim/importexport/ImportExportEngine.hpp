#pragma once

#include <nexussim/core/EngineStatus.hpp>
#include <nexussim/core/Result.hpp>
#include <nexussim/importexport/ImportExportTypes.hpp>

#include <filesystem>
#include <string>
#include <vector>

namespace nexussim::importexport {

// Authoritative Import/Export Engine for NexusSim.
//
// Exports and imports NexusSim project archives in a safe, portable
// directory-based format (.nxs). Also exports diagnostics and the
// component registry as standalone JSON reports.
//
// Archive format: a directory containing nexussim-archive.json (manifest)
// plus a copy of the project tree (minus cache and logs by default).
//
// Safety guarantees:
//   - Path traversal is blocked during import: no archive entry can escape
//     the target directory.
//   - Overwrite is blocked unless explicitly requested.
//   - Partial import failures are cleaned up where possible.
//   - No shell execution, no arbitrary file access outside the given paths.
class ImportExportEngine {
public:
    ImportExportEngine() = default;

    std::string        name()   const;
    core::EngineStatus status() const;

    // Export a project directory to a portable archive directory.
    // Creates <targetPath>/ with nexussim-archive.json and project files.
    // Excludes .nexussim/cache/ and logs/ by default.
    ExportResult exportProjectArchive(const ExportProjectRequest& request);

    // Import a .nxs archive directory into <targetParentDir>/<projectName>/.
    // Validates the archive manifest and project manifest before copying.
    // Rolls back the target directory on partial failure.
    ImportResult importProjectArchive(const ImportProjectRequest& request);

    // Export all diagnostics from a project to a JSON file.
    ExportResult exportDiagnosticsJson(const ExportDiagnosticsRequest& request);

    // Export all components from the registry to a JSON file.
    ExportResult exportComponentRegistryJson(const ExportComponentsRequest& request);

private:
    // Returns true if candidate stays lexically within base (no traversal).
    static bool isPathSafe(const std::filesystem::path& base,
                            const std::filesystem::path& candidate);

    // Copy all files from srcDir into dstDir recursively, skipping excluded
    // subdirectory names. Returns the number of files copied.
    static core::Result<std::size_t> copyDirectorySafe(
        const std::filesystem::path& srcDir,
        const std::filesystem::path& dstDir,
        const std::vector<std::string>& excludeNames = {});

    // Write nexussim-archive.json into archiveRoot using the project manifest.
    static core::Result<bool> writeArchiveManifest(
        const std::filesystem::path& archiveRoot,
        const std::string& projectName,
        const std::string& projectId);

    // Read and validate nexussim-archive.json in archiveRoot.
    // Returns the project name stored in the manifest.
    static core::Result<std::string> readArchiveManifest(
        const std::filesystem::path& archiveRoot);

    // Remove targetPath tree on partial import failure.
    static void rollbackImport(const std::filesystem::path& targetPath) noexcept;

    // Locate builtin-components.json relative to CWD.
    static std::filesystem::path findDefaultRegistry();

    static std::string nowIso8601();
};

} // namespace nexussim::importexport
