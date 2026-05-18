#include <nexussim/simulation/SimulationRuntime.hpp>

#include <nlohmann/json.hpp>

#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

namespace nexussim::simulation {

namespace {

// Erase-on-overflow ring buffer: keep the newest kMaxEvents events.
constexpr std::size_t kMaxEvents = 1000;
// Snapshot returns at most this many recent events.
constexpr std::size_t kSnapshotEvents = 50;

} // namespace

// ─────────────────────────────────────────────────────────────────────────────
// Public interface
// ─────────────────────────────────────────────────────────────────────────────

std::string SimulationRuntime::name() const {
    return "SimulationRuntime";
}

core::EngineStatus SimulationRuntime::status() const {
    return core::EngineStatus{
        .name    = name(),
        .state   = core::EngineState::Ready,
        .version = "0.1.0",
        .message = "Simulation Runtime ready. Deterministic clock, GPIO net propagation, "
                   "virtual component state for LED/Button/Servo/DCMotor/Ultrasonic."
    };
}

void SimulationRuntime::setElectricalEngine(
    const electrical::ElectricalEngine* engine) noexcept {
    electrical_ = engine;
}

void SimulationRuntime::setRegistry(
    const registry::ComponentRegistryEngine* registry) noexcept {
    registry_ = registry;
}

void SimulationRuntime::setFirmwareEngine(
    const firmware::FirmwareEngine* firmware) noexcept {
    firmware_ = firmware;
}

// ── loadProject ───────────────────────────────────────────────────────────────

RuntimeLoadResult SimulationRuntime::loadProject(
    const std::filesystem::path& projectRoot) {

    // Reset all runtime state.
    state_        = RuntimeState::NotStarted;
    currentTick_  = 0;
    elapsedMs_    = 0.0;
    config_       = RuntimeConfig{};
    components_.clear();
    netStates_.clear();
    recentEvents_.clear();
    diagnostics_.clear();

    RuntimeLoadResult result;

    std::error_code ec;
    projectRoot_ = std::filesystem::absolute(projectRoot, ec);
    if (ec) {
        result.errorCode    = "INVALID_PATH";
        result.errorMessage = "Cannot resolve absolute path for: " + projectRoot.string();
        return result;
    }

    if (!std::filesystem::is_directory(projectRoot_, ec)) {
        result.errorCode    = "PROJECT_NOT_FOUND";
        result.errorMessage = "Project root is not a directory: " + projectRoot_.string();
        return result;
    }

    const std::filesystem::path runtimePath =
        projectRoot_ / "simulation" / "runtime.json";

    if (std::filesystem::exists(runtimePath, ec)) {
        auto parseResult = parseRuntimeJson(runtimePath);
        if (!parseResult.success) {
            return parseResult;
        }
        result.diagnostics.insert(result.diagnostics.end(),
                                  parseResult.diagnostics.begin(),
                                  parseResult.diagnostics.end());
    }
    // Missing runtime.json is acceptable — use defaults.

    // Validate tick rate.
    if (config_.tickRateHz <= 0.0) {
        RuntimeDiagnostic d;
        d.severity     = RuntimeDiagnosticSeverity::Error;
        d.code         = "runtime.invalid_tick_rate";
        d.message      = "Tick rate must be positive; got " +
                         std::to_string(config_.tickRateHz) + " Hz.";
        d.suggestedFix = "Set simulation.tickRateHz to a positive value in runtime.json.";
        result.diagnostics.push_back(d);
        result.errorCode    = "INVALID_TICK_RATE";
        result.errorMessage = d.message;
        return result;
    }

    initializeComponents();

    // Warn on unsupported simulation models.
    for (const auto& [instanceId, comp] : components_) {
        if (!comp.supported) {
            RuntimeDiagnostic d;
            d.severity     = RuntimeDiagnosticSeverity::Warning;
            d.code         = "runtime.unsupported_simulation_model";
            d.message      = "Component '" + instanceId +
                             "' has an unknown simulation model and will be treated as generic.";
            d.instanceId   = instanceId;
            d.suggestedFix = "Set simulationModel to one of: "
                             "led, button, servo, dc_motor, ultrasonic, generic "
                             "in simulation/runtime.json.";
            result.diagnostics.push_back(d);
        }
    }

    // Persist diagnostics internally.
    for (const auto& d : result.diagnostics) {
        diagnostics_.push_back(d);
    }

    result.success = true;
    return result;
}

// ── State machine ─────────────────────────────────────────────────────────────

RuntimeCommandResult SimulationRuntime::start() {
    if (!isLegalTransition(state_, RuntimeState::Running)) {
        return illegalTransitionError(state_, RuntimeState::Running);
    }
    state_ = RuntimeState::Running;
    emitEvent(RuntimeEventType::StateChanged, "", "started");
    return {.success = true};
}

RuntimeCommandResult SimulationRuntime::pause() {
    if (!isLegalTransition(state_, RuntimeState::Paused)) {
        return illegalTransitionError(state_, RuntimeState::Paused);
    }
    state_ = RuntimeState::Paused;
    emitEvent(RuntimeEventType::StateChanged, "", "paused");
    return {.success = true};
}

RuntimeCommandResult SimulationRuntime::resume() {
    // resume() is only valid from Paused — start() is the path from NotStarted.
    if (state_ != RuntimeState::Paused) {
        return illegalTransitionError(state_, RuntimeState::Running);
    }
    state_ = RuntimeState::Running;
    emitEvent(RuntimeEventType::StateChanged, "", "resumed");
    return {.success = true};
}

RuntimeCommandResult SimulationRuntime::stop() {
    if (!isLegalTransition(state_, RuntimeState::Stopped)) {
        return illegalTransitionError(state_, RuntimeState::Stopped);
    }
    state_ = RuntimeState::Stopped;
    emitEvent(RuntimeEventType::StateChanged, "", "stopped");
    return {.success = true};
}

// ── Tick ──────────────────────────────────────────────────────────────────────

RuntimeTickResult SimulationRuntime::tick() {
    RuntimeTickResult result;
    result.currentTick = currentTick_;

    if (state_ != RuntimeState::Running) {
        result.errorCode    = "NOT_RUNNING";
        result.errorMessage = "Cannot tick: runtime is '" +
                              std::string(runtimeStateToString(state_)) +
                              "'. Call start() first.";
        return result;
    }

    ++currentTick_;
    elapsedMs_ += 1000.0 / config_.tickRateHz;

    emitEvent(RuntimeEventType::TickAdvanced, "",
              "tick=" + std::to_string(currentTick_));

    result.success      = true;
    result.ticksAdvanced = 1;
    result.currentTick  = currentTick_;
    return result;
}

RuntimeTickResult SimulationRuntime::tickFor(std::chrono::milliseconds duration) {
    RuntimeTickResult result;
    result.currentTick = currentTick_;

    if (state_ != RuntimeState::Running) {
        result.errorCode    = "NOT_RUNNING";
        result.errorMessage = "Cannot tick: runtime is '" +
                              std::string(runtimeStateToString(state_)) + "'.";
        return result;
    }

    const double msPerTick = (config_.tickRateHz > 0.0)
                             ? (1000.0 / config_.tickRateHz)
                             : 1000.0;
    const uint64_t ticks = static_cast<uint64_t>(
        static_cast<double>(duration.count()) / msPerTick);

    if (ticks == 0) {
        result.success      = true;
        result.ticksAdvanced = 0;
        result.currentTick  = currentTick_;
        return result;
    }

    currentTick_ += ticks;
    elapsedMs_   += static_cast<double>(duration.count());

    emitEvent(RuntimeEventType::TickAdvanced, "",
              "ticks=" + std::to_string(ticks) +
              " total=" + std::to_string(currentTick_));

    result.success       = true;
    result.ticksAdvanced = ticks;
    result.currentTick   = currentTick_;
    return result;
}

// ── GPIO / net ────────────────────────────────────────────────────────────────

RuntimeCommandResult SimulationRuntime::setDigitalPin(
    const RuntimePinRef& pin, bool high) {

    if (state_ == RuntimeState::Stopped) {
        return {.success     = false,
                .errorCode   = "RUNTIME_STOPPED",
                .errorMessage = "Cannot set pin: runtime is stopped."};
    }

    auto compIt = components_.find(pin.instanceId);
    if (compIt == components_.end()) {
        return {.success      = false,
                .errorCode    = "INSTANCE_NOT_FOUND",
                .errorMessage = "Component instance '" + pin.instanceId +
                                "' not found. Verify instanceId in runtime.json."};
    }

    // Locate the net this pin belongs to.
    std::string netId;
    for (const auto& cfg : config_.components) {
        if (cfg.instanceId != pin.instanceId) continue;
        const auto it = cfg.pinNets.find(pin.pin);
        if (it != cfg.pinNets.end()) {
            netId = it->second;
        }
        break;
    }

    if (netId.empty()) {
        // Pin has no net mapping — update only the local component pin.
        compIt->second.digitalPins[pin.pin] = high;
        updateModelState(compIt->second);
        emitEvent(RuntimeEventType::DigitalPinChanged, pin.instanceId,
                  "pin=" + pin.pin + " state=" + (high ? "high" : "low") +
                  " (unnetted)");
        return {.success = true};
    }

    netStates_[netId] = high;
    propagateNet(netId, high);
    return {.success = true};
}

// ── Sensor injection ──────────────────────────────────────────────────────────

RuntimeCommandResult SimulationRuntime::injectSensorValue(
    const SensorInjection& injection) {

    if (state_ == RuntimeState::Stopped) {
        return {.success      = false,
                .errorCode    = "RUNTIME_STOPPED",
                .errorMessage = "Cannot inject sensor value: runtime is stopped."};
    }

    auto it = components_.find(injection.instanceId);
    if (it == components_.end()) {
        return {.success      = false,
                .errorCode    = "INSTANCE_NOT_FOUND",
                .errorMessage = "Component instance '" + injection.instanceId +
                                "' not found. Verify instanceId in runtime.json."};
    }

    auto& comp            = it->second;
    const std::string& t  = injection.sensorType;

    if (t == "distance_cm") {
        if (!comp.ultrasonic.has_value()) {
            comp.ultrasonic = VirtualComponentState::UltrasonicState{};
        }
        comp.ultrasonic->distanceCm = injection.value;
        emitEvent(RuntimeEventType::SensorValueChanged, injection.instanceId,
                  "distance_cm=" + std::to_string(injection.value));

    } else if (t == "button_pressed") {
        if (!comp.button.has_value()) {
            comp.button = VirtualComponentState::ButtonState{};
        }
        comp.button->pressed = true;
        // If a specific pin is given, propagate that pin high through the net.
        if (injection.pinId.has_value() && !injection.pinId->empty()) {
            RuntimePinRef ref{injection.instanceId, *injection.pinId};
            setDigitalPin(ref, true);
        }
        emitEvent(RuntimeEventType::SensorValueChanged, injection.instanceId,
                  "button_pressed=true");

    } else if (t == "button_released") {
        if (!comp.button.has_value()) {
            comp.button = VirtualComponentState::ButtonState{};
        }
        comp.button->pressed = false;
        if (injection.pinId.has_value() && !injection.pinId->empty()) {
            RuntimePinRef ref{injection.instanceId, *injection.pinId};
            setDigitalPin(ref, false);
        }
        emitEvent(RuntimeEventType::SensorValueChanged, injection.instanceId,
                  "button_pressed=false");

    } else if (t == "servo_angle_deg") {
        if (!comp.servo.has_value()) {
            comp.servo = VirtualComponentState::ServoState{};
        }
        comp.servo->targetAngleDeg = injection.value;
        emitEvent(RuntimeEventType::ActuatorStateChanged, injection.instanceId,
                  "servo_angle_deg=" + std::to_string(injection.value));

    } else {
        return {.success      = false,
                .errorCode    = "UNKNOWN_SENSOR_TYPE",
                .errorMessage = "Unknown sensor type: '" + t + "'. "
                                "Supported: distance_cm, button_pressed, "
                                "button_released, servo_angle_deg."};
    }

    return {.success = true};
}

// ── Snapshot ──────────────────────────────────────────────────────────────────

RuntimeStateSnapshot SimulationRuntime::snapshot() const {
    RuntimeStateSnapshot snap;
    snap.state       = state_;
    snap.currentTick = currentTick_;
    snap.elapsedMs   = elapsedMs_;
    snap.diagnostics = diagnostics_;

    snap.components.reserve(components_.size());
    for (const auto& [id, comp] : components_) {
        snap.components.push_back(comp);
    }

    if (recentEvents_.size() <= kSnapshotEvents) {
        snap.recentEvents = recentEvents_;
    } else {
        snap.recentEvents.assign(
            recentEvents_.end() - static_cast<std::ptrdiff_t>(kSnapshotEvents),
            recentEvents_.end());
    }

    return snap;
}

// ─────────────────────────────────────────────────────────────────────────────
// Private helpers
// ─────────────────────────────────────────────────────────────────────────────

RuntimeLoadResult SimulationRuntime::parseRuntimeJson(
    const std::filesystem::path& path) {

    RuntimeLoadResult result;

    std::ifstream ifs(path);
    if (!ifs.is_open()) {
        result.errorCode    = "RUNTIME_JSON_NOT_READABLE";
        result.errorMessage = "Cannot open runtime.json: " + path.string();
        return result;
    }

    nlohmann::json j;
    try {
        ifs >> j;
    } catch (const std::exception& e) {
        result.errorCode    = "RUNTIME_JSON_PARSE_ERROR";
        result.errorMessage = std::string("Failed to parse runtime.json: ") +
                              e.what() + "  File: " + path.string();
        return result;
    }

    config_.schemaVersion = j.value("schemaVersion", "1.0.0");

    // Simulation settings.
    if (j.contains("simulation") && j.at("simulation").is_object()) {
        const auto& sim   = j.at("simulation");
        config_.tickRateHz    = sim.value("tickRateHz",   60.0);
        config_.deterministic = sim.value("deterministic", true);
    } else {
        config_.tickRateHz    = 60.0;
        config_.deterministic = true;
    }

    // Components array.
    if (j.contains("components") && j.at("components").is_array()) {
        for (const auto& item : j.at("components")) {
            try {
                RuntimeComponentConfig cfg;
                cfg.instanceId      = item.value("instanceId",      "");
                cfg.componentId     = item.value("componentId",     "");
                const std::string m = item.value("simulationModel", "generic");
                cfg.simulationModel = simulationModelFromString(m);

                if (item.contains("pinNets") && item.at("pinNets").is_object()) {
                    for (const auto& [pin, net] : item.at("pinNets").items()) {
                        cfg.pinNets[pin] = net.get<std::string>();
                    }
                }

                if (!cfg.instanceId.empty()) {
                    config_.components.push_back(std::move(cfg));
                }
            } catch (...) {
                // Skip malformed component entries.
            }
        }
    }

    // Nets array.
    if (j.contains("nets") && j.at("nets").is_array()) {
        for (const auto& item : j.at("nets")) {
            try {
                RuntimeNet net;
                net.netId = item.value("netId", "");

                if (item.contains("connections") &&
                    item.at("connections").is_array()) {
                    for (const auto& conn : item.at("connections")) {
                        RuntimeNetConnection c;
                        c.instanceId = conn.value("instanceId", "");
                        c.pin        = conn.value("pin",        "");
                        if (!c.instanceId.empty() && !c.pin.empty()) {
                            net.connections.push_back(std::move(c));
                        }
                    }
                }

                if (!net.netId.empty()) {
                    config_.nets.push_back(std::move(net));
                    netStates_[net.netId] = false;
                }
            } catch (...) {
                // Skip malformed net entries.
            }
        }
    }

    result.success = true;
    return result;
}

void SimulationRuntime::initializeComponents() {
    components_.clear();
    for (const auto& cfg : config_.components) {
        components_[cfg.instanceId] = buildInitialState(cfg);
    }
}

VirtualComponentState SimulationRuntime::buildInitialState(
    const RuntimeComponentConfig& cfg) const {

    VirtualComponentState comp;
    comp.instanceId      = cfg.instanceId;
    comp.componentId     = cfg.componentId;
    comp.simulationModel = cfg.simulationModel;

    switch (cfg.simulationModel) {
        case SimulationModel::LED:
            comp.led       = VirtualComponentState::LEDState{};
            comp.supported = true;
            break;
        case SimulationModel::Button:
            comp.button    = VirtualComponentState::ButtonState{};
            comp.supported = true;
            break;
        case SimulationModel::Servo:
            comp.servo     = VirtualComponentState::ServoState{};
            comp.supported = true;
            break;
        case SimulationModel::DCMotor:
            comp.dcMotor   = VirtualComponentState::DCMotorState{};
            comp.supported = true;
            break;
        case SimulationModel::Ultrasonic:
            comp.ultrasonic = VirtualComponentState::UltrasonicState{};
            comp.supported  = true;
            break;
        case SimulationModel::Generic:
            comp.supported = true;
            break;
        case SimulationModel::Unknown:
            comp.supported = false;
            break;
    }

    return comp;
}

void SimulationRuntime::propagateNet(const std::string& netId, bool high) {
    for (const auto& net : config_.nets) {
        if (net.netId != netId) continue;

        for (const auto& conn : net.connections) {
            auto it = components_.find(conn.instanceId);
            if (it == components_.end()) continue;
            it->second.digitalPins[conn.pin] = high;
            updateModelState(it->second);
        }

        emitEvent(RuntimeEventType::DigitalPinChanged, "",
                  "net=" + netId + " state=" + (high ? "high" : "low"));
        return;
    }

    // Net not in config — still record it.
    emitEvent(RuntimeEventType::DigitalPinChanged, "",
              "net=" + netId + " (unconfigured) state=" + (high ? "high" : "low"));
}

void SimulationRuntime::updateModelState(VirtualComponentState& comp) {
    switch (comp.simulationModel) {
        case SimulationModel::LED: {
            if (!comp.led.has_value()) comp.led = VirtualComponentState::LEDState{};
            bool signalHigh = false;
            for (const auto& [pinName, state] : comp.digitalPins) {
                // Skip ground / cathode pins when determining LED on-state.
                if (pinName == "K"  || pinName == "cathode" ||
                    pinName == "GND"|| pinName == "gnd"     || pinName == "-") {
                    continue;
                }
                if (state) { signalHigh = true; break; }
            }
            comp.led->on         = signalHigh;
            comp.led->brightness = signalHigh ? 1.0 : 0.0;
            break;
        }
        case SimulationModel::DCMotor: {
            if (!comp.dcMotor.has_value()) comp.dcMotor = VirtualComponentState::DCMotorState{};
            bool anyHigh = false;
            for (const auto& [pinName, state] : comp.digitalPins) {
                if (state) { anyHigh = true; break; }
            }
            comp.dcMotor->running = anyHigh;
            comp.dcMotor->speed   = anyHigh ? 1.0 : 0.0;
            break;
        }
        case SimulationModel::Servo: {
            if (!comp.servo.has_value()) comp.servo = VirtualComponentState::ServoState{};
            // Servo angle is primarily set via injectSensorValue("servo_angle_deg").
            // Pin state alone is insufficient for angle calculation without PWM duty cycle.
            break;
        }
        default:
            break;
    }
}

void SimulationRuntime::emitEvent(RuntimeEventType type,
                                   const std::string& instanceId,
                                   const std::string& detail) {
    if (recentEvents_.size() >= kMaxEvents) {
        recentEvents_.erase(recentEvents_.begin());
    }
    recentEvents_.push_back(RuntimeEvent{
        .type       = type,
        .tick       = currentTick_,
        .instanceId = instanceId,
        .detail     = detail,
    });
}

bool SimulationRuntime::isLegalTransition(RuntimeState from,
                                           RuntimeState to) const noexcept {
    switch (from) {
        case RuntimeState::NotStarted:
            return to == RuntimeState::Running;
        case RuntimeState::Running:
            return to == RuntimeState::Paused || to == RuntimeState::Stopped;
        case RuntimeState::Paused:
            return to == RuntimeState::Running || to == RuntimeState::Stopped;
        case RuntimeState::Stopped:
        case RuntimeState::Error:
            return false;
    }
    return false;
}

RuntimeCommandResult SimulationRuntime::illegalTransitionError(
    RuntimeState from, RuntimeState to) const {
    return {
        .success      = false,
        .errorCode    = "ILLEGAL_STATE_TRANSITION",
        .errorMessage = "Cannot transition from '" +
                        std::string(runtimeStateToString(from)) + "' to '" +
                        std::string(runtimeStateToString(to)) + "'. " +
                        "Verify the current runtime state before calling this command."
    };
}

} // namespace nexussim::simulation
