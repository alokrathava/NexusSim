#pragma once

#include <nexussim/core/EngineStatus.hpp>
#include <nexussim/simulation/RuntimeTypes.hpp>

#include <chrono>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

// Forward declarations for optional engine integrations (non-owning pointers).
namespace nexussim::electrical { class ElectricalEngine; }
namespace nexussim::registry   { class ComponentRegistryEngine; }
namespace nexussim::firmware   { class FirmwareEngine; }

namespace nexussim::simulation {

// Authoritative SimulationRuntime for NexusSim.
//
// Owns the deterministic simulation clock, virtual component states, GPIO/net
// propagation, sensor injection, and runtime diagnostics.  Must remain
// independent of UI rendering loops and cloud infrastructure.
//
// Architecture position:
//   ProjectEngine ──► SimulationRuntime ◄── ComponentRegistryEngine
//   ElectricalEngine ──► SimulationRuntime ◄── FirmwareEngine
//   SimulationRuntime ──► RuntimeEventBus (via emitEvent)
//   SimulationRuntime ──► VirtualComponentState map
//   SimulationRuntime ──► DiagnosticsEngine (via RuntimeDiagnostic list)
//
// Usage:
//   1. loadProject()         — parse simulation/runtime.json, init components.
//   2. start()               — begin simulation; state → Running.
//   3. tick() / tickFor()    — advance deterministic clock.
//   4. setDigitalPin()       — set GPIO high/low, propagate through nets.
//   5. injectSensorValue()   — update sensor state (distance, button, servo).
//   6. snapshot()            — read current runtime state.
//   7. pause() / resume() / stop() — lifecycle control.
class SimulationRuntime {
public:
    SimulationRuntime() = default;

    std::string        name()   const;
    core::EngineStatus status() const;

    // Optional engine integrations.  Non-owning; must outlive this runtime.
    void setElectricalEngine(const electrical::ElectricalEngine* engine)    noexcept;
    void setRegistry(const registry::ComponentRegistryEngine* registry)     noexcept;
    void setFirmwareEngine(const firmware::FirmwareEngine* firmware)        noexcept;

    // Load <projectRoot>/simulation/runtime.json.
    // A missing runtime.json is acceptable — defaults to tickRate=60, no components.
    RuntimeLoadResult loadProject(const std::filesystem::path& projectRoot);

    // State machine: NotStarted → Running → Paused ⇄ Running → Stopped.
    RuntimeCommandResult start();
    RuntimeCommandResult pause();
    RuntimeCommandResult resume();
    RuntimeCommandResult stop();

    // Advance deterministic clock.  tick() = one tick; tickFor() = N ticks.
    // Both no-op and return an error when state != Running.
    RuntimeTickResult tick();
    RuntimeTickResult tickFor(std::chrono::milliseconds duration);

    // Set a digital GPIO pin high/low and propagate the net state to all
    // connected components.  Allowed from NotStarted, Running, or Paused.
    RuntimeCommandResult setDigitalPin(const RuntimePinRef& pin, bool high);

    // Inject a sensor reading into a virtual component.
    // Supported sensorType values: "distance_cm", "button_pressed",
    // "button_released", "servo_angle_deg".
    RuntimeCommandResult injectSensorValue(const SensorInjection& injection);

    // Return a read-only snapshot of the current runtime state.
    RuntimeStateSnapshot snapshot() const;

private:
    RuntimeState state_{RuntimeState::NotStarted};
    uint64_t     currentTick_{0};
    double       elapsedMs_{0.0};

    std::filesystem::path projectRoot_;
    RuntimeConfig         config_;

    // instanceId → live virtual state
    std::unordered_map<std::string, VirtualComponentState> components_;
    // netId → logical high (true) / low (false)
    std::unordered_map<std::string, bool> netStates_;

    std::vector<RuntimeEvent>      recentEvents_;
    std::vector<RuntimeDiagnostic> diagnostics_;

    // Optional engine integrations (non-owning)
    const electrical::ElectricalEngine*      electrical_{nullptr};
    const registry::ComponentRegistryEngine* registry_{nullptr};
    const firmware::FirmwareEngine*          firmware_{nullptr};

    // ── Private helpers ───────────────────────────────────────────────────────
    RuntimeLoadResult     parseRuntimeJson(const std::filesystem::path& path);
    void                  initializeComponents();
    void                  propagateNet(const std::string& netId, bool high);
    void                  updateModelState(VirtualComponentState& comp);
    void                  emitEvent(RuntimeEventType type,
                                    const std::string& instanceId,
                                    const std::string& detail);
    bool                  isLegalTransition(RuntimeState from,
                                            RuntimeState to) const noexcept;
    RuntimeCommandResult  illegalTransitionError(RuntimeState from,
                                                 RuntimeState to) const;
    VirtualComponentState buildInitialState(const RuntimeComponentConfig& cfg) const;
};

} // namespace nexussim::simulation
