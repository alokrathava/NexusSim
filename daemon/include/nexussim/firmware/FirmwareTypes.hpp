#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace nexussim::firmware {

enum class FirmwareFramework {
    PlatformIO,
    ArduinoCLI,
    CMakeEmbedded,
    Unknown
};

enum class FirmwareDiagnosticSeverity {
    Error,
    Warning,
    Info
};

// Single firmware target binding: maps a firmware project to a hardware instance.
struct FirmwareTarget {
    std::string targetId;                  // e.g. "esp32-main"
    std::string instanceId;                // hardware graph component instance
    FirmwareFramework framework{FirmwareFramework::Unknown};
    std::filesystem::path projectPath;     // absolute path to firmware project dir
    std::string board;                     // board ID, e.g. "esp32dev"
    std::filesystem::path buildArtifact;   // relative path to compiled output
};

// A discovered (not yet bound) firmware project under workspace/firmware/.
struct FirmwareProject {
    std::filesystem::path projectPath;
    FirmwareFramework framework{FirmwareFramework::Unknown};
    std::string detectedBoard;  // parsed from platformio.ini if available
    std::string sketchName;     // stem of .ino file for Arduino projects
};

// Diagnostic emitted by FirmwareEngine operations.
struct FirmwareDiagnostic {
    FirmwareDiagnosticSeverity severity{FirmwareDiagnosticSeverity::Info};
    std::string code;
    std::string message;
    std::string reason;
    std::string suggestedFix;
    std::string targetId;  // empty = project-level diagnostic
};

// Result of loadProject().
struct FirmwareLoadResult {
    bool success{false};
    std::string errorCode;
    std::string errorMessage;
    std::vector<FirmwareTarget> targets;
    std::vector<FirmwareDiagnostic> diagnostics;
};

// Result of detectFirmwareProjects().
struct FirmwareDetectionResult {
    std::vector<FirmwareProject> discovered;
    std::vector<FirmwareDiagnostic> diagnostics;
};

// Result of validateBindings().
struct FirmwareValidationResult {
    bool valid{false};
    std::vector<FirmwareDiagnostic> diagnostics;
};

// Shell-injection-safe build command descriptor.
struct FirmwareBuildCommand {
    std::string tool;                  // executable name (validated safe)
    std::vector<std::string> args;     // arguments (individually validated)
    std::filesystem::path workingDir;
};

// Result of createBuildPlan().
struct FirmwareBuildPlanResult {
    bool success{false};
    std::string errorCode;
    std::string errorMessage;
    FirmwareBuildCommand command;
    std::string targetId;
};

// Result of buildTarget().
struct FirmwareBuildResult {
    bool success{false};
    std::string errorCode;
    std::string errorMessage;
    std::string output;           // captured stdout + stderr
    int exitCode{-1};
    std::optional<std::filesystem::path> artifactPath;
    std::vector<FirmwareDiagnostic> diagnostics;
};

inline const char* firmwareFrameworkToString(FirmwareFramework f) noexcept {
    switch (f) {
        case FirmwareFramework::PlatformIO:    return "platformio";
        case FirmwareFramework::ArduinoCLI:    return "arduino-cli";
        case FirmwareFramework::CMakeEmbedded: return "cmake-embedded";
        case FirmwareFramework::Unknown:       return "unknown";
    }
    return "unknown";
}

inline const char* firmwareDiagSeverityToString(FirmwareDiagnosticSeverity s) noexcept {
    switch (s) {
        case FirmwareDiagnosticSeverity::Error:   return "error";
        case FirmwareDiagnosticSeverity::Warning: return "warning";
        case FirmwareDiagnosticSeverity::Info:    return "info";
    }
    return "info";
}

} // namespace nexussim::firmware
