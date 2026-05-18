#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace nexussim::simulation {

// ─── State machine ────────────────────────────────────────────────────────────

enum class RuntimeState {
    NotStarted,
    Running,
    Paused,
    Stopped,
    Error
};

inline const char* runtimeStateToString(RuntimeState s) noexcept {
    switch (s) {
        case RuntimeState::NotStarted: return "not_started";
        case RuntimeState::Running:    return "running";
        case RuntimeState::Paused:     return "paused";
        case RuntimeState::Stopped:    return "stopped";
        case RuntimeState::Error:      return "error";
    }
    return "unknown";
}

// ─── Simulation models ────────────────────────────────────────────────────────

enum class SimulationModel {
    Generic,
    LED,
    Button,
    Servo,
    DCMotor,
    Ultrasonic,
    Unknown
};

inline SimulationModel simulationModelFromString(const std::string& s) noexcept {
    if (s == "led")        return SimulationModel::LED;
    if (s == "button")     return SimulationModel::Button;
    if (s == "servo")      return SimulationModel::Servo;
    if (s == "dc_motor")   return SimulationModel::DCMotor;
    if (s == "ultrasonic") return SimulationModel::Ultrasonic;
    if (s == "generic")    return SimulationModel::Generic;
    return SimulationModel::Unknown;
}

inline const char* simulationModelToString(SimulationModel m) noexcept {
    switch (m) {
        case SimulationModel::Generic:    return "generic";
        case SimulationModel::LED:        return "led";
        case SimulationModel::Button:     return "button";
        case SimulationModel::Servo:      return "servo";
        case SimulationModel::DCMotor:    return "dc_motor";
        case SimulationModel::Ultrasonic: return "ultrasonic";
        case SimulationModel::Unknown:    return "unknown";
    }
    return "unknown";
}

// ─── References & injection ───────────────────────────────────────────────────

struct RuntimePinRef {
    std::string instanceId;
    std::string pin;
};

struct SensorInjection {
    std::string instanceId;
    std::string sensorType;          // "distance_cm", "button_pressed", "button_released"
    double value{0.0};
    std::optional<std::string> pinId;
};

// ─── Net topology ─────────────────────────────────────────────────────────────

struct RuntimeNetConnection {
    std::string instanceId;
    std::string pin;
};

struct RuntimeNet {
    std::string netId;
    std::vector<RuntimeNetConnection> connections;
};

// ─── Configuration ────────────────────────────────────────────────────────────

struct RuntimeComponentConfig {
    std::string instanceId;
    std::string componentId;
    SimulationModel simulationModel{SimulationModel::Generic};
    std::unordered_map<std::string, std::string> pinNets;  // pin -> netId
};

struct RuntimeConfig {
    std::string schemaVersion{"1.0.0"};
    double tickRateHz{60.0};
    bool deterministic{true};
    std::vector<RuntimeComponentConfig> components;
    std::vector<RuntimeNet> nets;
};

// ─── Events ───────────────────────────────────────────────────────────────────

enum class RuntimeEventType {
    StateChanged,
    DigitalPinChanged,
    SensorValueChanged,
    ActuatorStateChanged,
    TickAdvanced
};

struct RuntimeEvent {
    RuntimeEventType type;
    uint64_t tick{0};
    std::string instanceId;
    std::string detail;
};

// ─── Diagnostics ──────────────────────────────────────────────────────────────

enum class RuntimeDiagnosticSeverity { Error, Warning, Info };

inline const char* runtimeDiagSeverityToString(RuntimeDiagnosticSeverity s) noexcept {
    switch (s) {
        case RuntimeDiagnosticSeverity::Error:   return "error";
        case RuntimeDiagnosticSeverity::Warning: return "warning";
        case RuntimeDiagnosticSeverity::Info:    return "info";
    }
    return "info";
}

struct RuntimeDiagnostic {
    RuntimeDiagnosticSeverity severity{RuntimeDiagnosticSeverity::Info};
    std::string code;
    std::string message;
    std::string instanceId;
    std::string suggestedFix;
};

// ─── Result types ─────────────────────────────────────────────────────────────

struct RuntimeLoadResult {
    bool success{false};
    std::string errorCode;
    std::string errorMessage;
    std::vector<RuntimeDiagnostic> diagnostics;
};

struct RuntimeCommandResult {
    bool success{false};
    std::string errorCode;
    std::string errorMessage;
};

struct RuntimeTickResult {
    bool success{false};
    uint64_t ticksAdvanced{0};
    uint64_t currentTick{0};
    std::string errorCode;
    std::string errorMessage;
};

// ─── Virtual component state ──────────────────────────────────────────────────

struct VirtualComponentState {
    std::string instanceId;
    std::string componentId;
    SimulationModel simulationModel{SimulationModel::Generic};
    bool supported{true};

    std::unordered_map<std::string, bool>   digitalPins;
    std::unordered_map<std::string, double> analogPins;

    struct LEDState     { bool on{false}; double brightness{0.0}; };
    struct ButtonState  { bool pressed{false}; };
    struct ServoState   { double targetAngleDeg{90.0}; };
    struct DCMotorState { double speed{0.0}; bool forward{true}; bool running{false}; };
    struct UltrasonicState { double distanceCm{100.0}; };

    std::optional<LEDState>        led;
    std::optional<ButtonState>     button;
    std::optional<ServoState>      servo;
    std::optional<DCMotorState>    dcMotor;
    std::optional<UltrasonicState> ultrasonic;
};

// ─── Snapshot ─────────────────────────────────────────────────────────────────

struct RuntimeStateSnapshot {
    RuntimeState state{RuntimeState::NotStarted};
    uint64_t currentTick{0};
    double elapsedMs{0.0};
    std::vector<VirtualComponentState> components;
    std::vector<RuntimeEvent>          recentEvents;
    std::vector<RuntimeDiagnostic>     diagnostics;
};

} // namespace nexussim::simulation
