#pragma once

#include <nexussim/core/EngineStatus.hpp>
#include <nexussim/firmware/FirmwareTypes.hpp>
#include <nexussim/registry/ComponentRegistryEngine.hpp>

#include <filesystem>
#include <string>
#include <utility>
#include <vector>

namespace nexussim::firmware {

// Authoritative Firmware Engine for NexusSim.
//
// Manages firmware project detection, target-to-hardware binding, build command
// preparation, artifact discovery, and binding validation.
//
// Architecture position:
//   ProjectEngine → FirmwareEngine ← ComponentRegistryEngine
//   FirmwareEngine → SimulationRuntime (runtime.json targets)
//   FirmwareEngine → DiagnosticsEngine
//   FirmwareEngine → PlatformIO / Arduino CLI (safe process execution)
//
// Usage:
//   1. loadProject()             — scan runtime.json for existing firmware targets.
//   2. detectFirmwareProjects()  — scan firmware/ folder and classify project types.
//   3. validateBindings()        — validate target paths, boards, instance IDs.
//   4. createBuildPlan(targetId) — build a safe command descriptor. Does not execute.
//   5. buildTarget(targetId)     — execute build if tool exists; capture output.
class FirmwareEngine {
public:
    FirmwareEngine();
    explicit FirmwareEngine(const registry::ComponentRegistryEngine* registry);

    core::EngineStatus status() const;
    std::string name() const;

    // Attach or replace the component registry. Does not take ownership.
    void setRegistry(const registry::ComponentRegistryEngine* registry) noexcept;

    // Load firmware targets from <projectRoot>/simulation/runtime.json.
    // A missing runtime.json is not an error; it results in zero targets.
    FirmwareLoadResult loadProject(const std::filesystem::path& projectRoot);

    // Scan <projectRoot>/firmware/ for firmware projects.
    // Does not modify internal state; can be called before or after loadProject.
    FirmwareDetectionResult detectFirmwareProjects() const;

    // Validate all loaded target bindings: paths, boards, instance IDs, artifact safety.
    FirmwareValidationResult validateBindings() const;

    // Build a safe, shell-injection-free command for the given target. Does not execute.
    FirmwareBuildPlanResult createBuildPlan(const std::string& targetId) const;

    // Execute the build for the given target. Requires the build tool in PATH.
    // Captures combined stdout+stderr. Returns structured error if tool is missing.
    FirmwareBuildResult buildTarget(const std::string& targetId) const;

    // Return all loaded targets from the last loadProject() call.
    std::vector<FirmwareTarget> listTargets() const;

private:
    std::vector<FirmwareTarget> targets_;
    std::filesystem::path projectRoot_;
    const registry::ComponentRegistryEngine* registry_{nullptr};

    // Classify one subdirectory inside firmware/ by inspecting its contents.
    FirmwareProject detectProject(const std::filesystem::path& dir) const;

    // Read targets array from simulation/runtime.json. Returns empty on missing/invalid.
    std::vector<FirmwareTarget> loadTargetsFromRuntime(
        const std::filesystem::path& runtimePath) const;

    // Return true iff artifactPath resolves to a location inside projectPath.
    bool isArtifactPathSafe(const std::filesystem::path& projectPath,
                             const std::filesystem::path& artifactPath) const;

    // Check whether tool is reachable via PATH (no subprocess launched).
    bool toolExists(const std::string& tool) const;

    // Run tool with args in workingDir; return {exitCode, combinedOutput}.
    std::pair<int, std::string> runProcess(
        const std::string& tool,
        const std::vector<std::string>& args,
        const std::filesystem::path& workingDir) const;
};

} // namespace nexussim::firmware
