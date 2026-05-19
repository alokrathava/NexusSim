#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace nexussim::importexport {

// ── Requests ──────────────────────────────────────────────────────────────────

struct ExportProjectRequest {
    std::filesystem::path sourceProjectPath;
    std::filesystem::path targetPath;        // target directory to create (e.g. Foo.nxs/)
    bool overwriteIfExists{false};
    bool excludeCache{true};
    bool excludeLogs{true};
};

struct ImportProjectRequest {
    std::filesystem::path archivePath;       // source .nxs archive directory
    std::filesystem::path targetParentDir;   // parent directory to import into
    bool overwriteIfExists{false};
};

struct ExportDiagnosticsRequest {
    std::filesystem::path sourceProjectPath;
    std::filesystem::path targetJsonPath;
    bool overwriteIfExists{false};
};

struct ExportComponentsRequest {
    std::filesystem::path targetJsonPath;
    std::filesystem::path registryPath;      // optional; uses built-in registry if empty
    bool overwriteIfExists{false};
};

// ── Results ───────────────────────────────────────────────────────────────────

struct ExportResult {
    bool success{false};
    std::filesystem::path outputPath;
    std::string errorCode;
    std::string errorMessage;
    std::size_t filesCopied{0};
    std::vector<std::string> warnings;

    static ExportResult ok(std::filesystem::path path, std::size_t files = 0) {
        ExportResult r;
        r.success     = true;
        r.outputPath  = std::move(path);
        r.filesCopied = files;
        return r;
    }

    static ExportResult err(std::string code, std::string message) {
        ExportResult r;
        r.success      = false;
        r.errorCode    = std::move(code);
        r.errorMessage = std::move(message);
        return r;
    }
};

struct ImportResult {
    bool success{false};
    std::filesystem::path importedProjectPath;
    std::string errorCode;
    std::string errorMessage;
    std::size_t filesCopied{0};
    std::vector<std::string> warnings;

    static ImportResult ok(std::filesystem::path path, std::size_t files = 0) {
        ImportResult r;
        r.success             = true;
        r.importedProjectPath = std::move(path);
        r.filesCopied         = files;
        return r;
    }

    static ImportResult err(std::string code, std::string message) {
        ImportResult r;
        r.success      = false;
        r.errorCode    = std::move(code);
        r.errorMessage = std::move(message);
        return r;
    }
};

} // namespace nexussim::importexport
