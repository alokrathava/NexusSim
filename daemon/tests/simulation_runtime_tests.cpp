// SimulationRuntime tests.
//
// Covers: config loading, state machine, deterministic clock, GPIO net
// propagation, virtual component state updates, sensor injection, and
// unsupported-model diagnostics.  All I/O uses real temp directories.

#include <algorithm>
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include <nexussim/simulation/SimulationRuntime.hpp>
#include <nexussim/simulation/RuntimeTypes.hpp>

namespace {

namespace fs = std::filesystem;
using namespace nexussim::simulation;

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
            fail(testName, "EXPECT(" #expr ") at line " + std::to_string(__LINE__)); \
            return; \
        } \
    } while (false)

struct TempGuard {
    fs::path path;
    explicit TempGuard(const std::string& suffix) {
        path = fs::temp_directory_path() /
               ("nexussim_rttest_" + suffix + "_" + std::to_string(std::rand()));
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

// Create a minimal project directory (no runtime.json).
void makeMinimalProject(const fs::path& root) {
    fs::create_directories(root / "simulation");
    writeFile(root / "nexus.project.json", R"({
        "schemaVersion": "0.1.0",
        "project": {"id": "rt-test", "name": "RT Test", "version": "0.1.0"}
    })");
}

// Write a runtime.json with full component + net definitions.
void makeRuntimeJson(const fs::path& root, const std::string& content) {
    fs::create_directories(root / "simulation");
    writeFile(root / "simulation" / "runtime.json", content);
}

// ── Test 1: Load runtime config ───────────────────────────────────────────────

static void testLoadRuntimeConfig() {
    const std::string testName = "LoadRuntimeConfig";
    TempGuard tmp("load");
    makeMinimalProject(tmp.path);

    makeRuntimeJson(tmp.path, R"({
        "schemaVersion": "1.0.0",
        "simulation": { "tickRateHz": 30, "deterministic": true },
        "components": [],
        "nets": []
    })");

    SimulationRuntime rt;
    const auto result = rt.loadProject(tmp.path);
    EXPECT(result.success);
    EXPECT(result.errorCode.empty());

    const auto snap = rt.snapshot();
    EXPECT(snap.state == RuntimeState::NotStarted);
    EXPECT(snap.currentTick == 0);
    pass(testName);
}

// ── Test 2: Start runtime ─────────────────────────────────────────────────────

static void testStartRuntime() {
    const std::string testName = "StartRuntime";
    TempGuard tmp("start");
    makeMinimalProject(tmp.path);

    SimulationRuntime rt;
    rt.loadProject(tmp.path);

    const auto r = rt.start();
    EXPECT(r.success);

    const auto snap = rt.snapshot();
    EXPECT(snap.state == RuntimeState::Running);
    pass(testName);
}

// ── Test 3: Pause / resume / stop legal transitions ───────────────────────────

static void testPauseResumeStop() {
    const std::string testName = "PauseResumeStop";
    TempGuard tmp("prs");
    makeMinimalProject(tmp.path);

    SimulationRuntime rt;
    rt.loadProject(tmp.path);

    EXPECT(rt.start().success);
    EXPECT(rt.snapshot().state == RuntimeState::Running);

    EXPECT(rt.pause().success);
    EXPECT(rt.snapshot().state == RuntimeState::Paused);

    EXPECT(rt.resume().success);
    EXPECT(rt.snapshot().state == RuntimeState::Running);

    EXPECT(rt.stop().success);
    EXPECT(rt.snapshot().state == RuntimeState::Stopped);

    pass(testName);
}

// ── Test 4: Illegal transition returns error ──────────────────────────────────

static void testIllegalTransition() {
    const std::string testName = "IllegalTransition";
    TempGuard tmp("illegal");
    makeMinimalProject(tmp.path);

    SimulationRuntime rt;
    rt.loadProject(tmp.path);

    // Cannot pause before starting.
    auto r1 = rt.pause();
    EXPECT(!r1.success);
    EXPECT(r1.errorCode == "ILLEGAL_STATE_TRANSITION");

    // Cannot resume before starting.
    auto r2 = rt.resume();
    EXPECT(!r2.success);
    EXPECT(r2.errorCode == "ILLEGAL_STATE_TRANSITION");

    rt.start();
    rt.stop();

    // Cannot start again after stopped.
    auto r3 = rt.start();
    EXPECT(!r3.success);
    EXPECT(r3.errorCode == "ILLEGAL_STATE_TRANSITION");

    // Cannot pause after stopped.
    auto r4 = rt.pause();
    EXPECT(!r4.success);

    pass(testName);
}

// ── Test 5: Tick advances clock when running ──────────────────────────────────

static void testTickAdvancesClockWhenRunning() {
    const std::string testName = "TickAdvancesClockWhenRunning";
    TempGuard tmp("tick_run");
    makeMinimalProject(tmp.path);

    SimulationRuntime rt;
    rt.loadProject(tmp.path);
    rt.start();

    const auto t1 = rt.tick();
    EXPECT(t1.success);
    EXPECT(t1.ticksAdvanced == 1);
    EXPECT(t1.currentTick == 1);

    const auto t2 = rt.tickFor(std::chrono::milliseconds(500));
    EXPECT(t2.success);
    EXPECT(t2.ticksAdvanced > 0);  // 500ms at 60Hz ≈ 30 ticks
    EXPECT(t2.currentTick > 1);

    pass(testName);
}

// ── Test 6: Tick does not advance when paused ─────────────────────────────────

static void testTickDoesNotAdvanceWhenPaused() {
    const std::string testName = "TickDoesNotAdvanceWhenPaused";
    TempGuard tmp("tick_pause");
    makeMinimalProject(tmp.path);

    SimulationRuntime rt;
    rt.loadProject(tmp.path);
    rt.start();
    rt.pause();

    const uint64_t before = rt.snapshot().currentTick;
    const auto t = rt.tick();
    EXPECT(!t.success);
    EXPECT(t.errorCode == "NOT_RUNNING");
    EXPECT(rt.snapshot().currentTick == before);

    pass(testName);
}

// ── Test 7: GPIO high propagates through net ──────────────────────────────────

static void testGpioHighPropagatesThroughNet() {
    const std::string testName = "GpioHighPropagatesThroughNet";
    TempGuard tmp("net");
    makeMinimalProject(tmp.path);

    makeRuntimeJson(tmp.path, R"({
        "schemaVersion": "1.0.0",
        "simulation": { "tickRateHz": 60 },
        "components": [
            {
                "instanceId": "mcu_1",
                "componentId": "board.esp32.devkit",
                "simulationModel": "generic",
                "pinNets": { "GPIO5": "net_led_signal" }
            },
            {
                "instanceId": "led_1",
                "componentId": "actuator.led.generic",
                "simulationModel": "led",
                "pinNets": { "A": "net_led_signal" }
            }
        ],
        "nets": [
            {
                "netId": "net_led_signal",
                "connections": [
                    { "instanceId": "mcu_1",  "pin": "GPIO5" },
                    { "instanceId": "led_1",  "pin": "A" }
                ]
            }
        ]
    })");

    SimulationRuntime rt;
    const auto lr = rt.loadProject(tmp.path);
    EXPECT(lr.success);
    rt.start();

    // Set MCU GPIO5 high — should propagate to net_led_signal.
    const auto r = rt.setDigitalPin({"mcu_1", "GPIO5"}, true);
    EXPECT(r.success);

    // Verify both components saw the pin go high.
    const auto snap = rt.snapshot();
    const auto mcuIt = std::find_if(
        snap.components.begin(), snap.components.end(),
        [](const auto& c) { return c.instanceId == "mcu_1"; });
    EXPECT(mcuIt != snap.components.end());
    EXPECT(mcuIt->digitalPins.count("GPIO5") > 0);
    EXPECT(mcuIt->digitalPins.at("GPIO5") == true);

    const auto ledIt = std::find_if(
        snap.components.begin(), snap.components.end(),
        [](const auto& c) { return c.instanceId == "led_1"; });
    EXPECT(ledIt != snap.components.end());
    EXPECT(ledIt->digitalPins.at("A") == true);

    pass(testName);
}

// ── Test 8: LED state updates when net goes high ──────────────────────────────

static void testLedStateUpdatesOnNetChange() {
    const std::string testName = "LedStateUpdatesOnNetChange";
    TempGuard tmp("led");
    makeMinimalProject(tmp.path);

    makeRuntimeJson(tmp.path, R"({
        "schemaVersion": "1.0.0",
        "simulation": { "tickRateHz": 60 },
        "components": [
            {
                "instanceId": "led_1",
                "componentId": "actuator.led.generic",
                "simulationModel": "led",
                "pinNets": { "A": "net_ctrl" }
            }
        ],
        "nets": [
            {
                "netId": "net_ctrl",
                "connections": [ { "instanceId": "led_1", "pin": "A" } ]
            }
        ]
    })");

    SimulationRuntime rt;
    rt.loadProject(tmp.path);
    rt.start();

    // Initially LED should be off.
    {
        const auto snap = rt.snapshot();
        const auto it = std::find_if(snap.components.begin(), snap.components.end(),
            [](const auto& c) { return c.instanceId == "led_1"; });
        EXPECT(it != snap.components.end());
        EXPECT(it->led.has_value());
        EXPECT(it->led->on == false);
    }

    // Drive net high.
    rt.setDigitalPin({"led_1", "A"}, true);

    {
        const auto snap = rt.snapshot();
        const auto it = std::find_if(snap.components.begin(), snap.components.end(),
            [](const auto& c) { return c.instanceId == "led_1"; });
        EXPECT(it->led->on == true);
        EXPECT(it->led->brightness == 1.0);
    }

    // Drive net low — LED off.
    rt.setDigitalPin({"led_1", "A"}, false);
    {
        const auto snap = rt.snapshot();
        const auto it = std::find_if(snap.components.begin(), snap.components.end(),
            [](const auto& c) { return c.instanceId == "led_1"; });
        EXPECT(it->led->on == false);
    }

    pass(testName);
}

// ── Test 9: Button injection updates state ────────────────────────────────────

static void testButtonInjectionUpdatesState() {
    const std::string testName = "ButtonInjectionUpdatesState";
    TempGuard tmp("btn");
    makeMinimalProject(tmp.path);

    makeRuntimeJson(tmp.path, R"({
        "schemaVersion": "1.0.0",
        "simulation": { "tickRateHz": 60 },
        "components": [
            {
                "instanceId": "btn_1",
                "componentId": "input.button.generic",
                "simulationModel": "button",
                "pinNets": {}
            }
        ],
        "nets": []
    })");

    SimulationRuntime rt;
    rt.loadProject(tmp.path);
    rt.start();

    SensorInjection inj;
    inj.instanceId  = "btn_1";
    inj.sensorType  = "button_pressed";
    inj.value       = 1.0;

    EXPECT(rt.injectSensorValue(inj).success);

    {
        const auto snap = rt.snapshot();
        const auto it = std::find_if(snap.components.begin(), snap.components.end(),
            [](const auto& c) { return c.instanceId == "btn_1"; });
        EXPECT(it != snap.components.end());
        EXPECT(it->button.has_value());
        EXPECT(it->button->pressed == true);
    }

    inj.sensorType = "button_released";
    EXPECT(rt.injectSensorValue(inj).success);

    {
        const auto snap = rt.snapshot();
        const auto it = std::find_if(snap.components.begin(), snap.components.end(),
            [](const auto& c) { return c.instanceId == "btn_1"; });
        EXPECT(it->button->pressed == false);
    }

    pass(testName);
}

// ── Test 10: Servo logical state updates ─────────────────────────────────────

static void testServoLogicalStateUpdates() {
    const std::string testName = "ServoLogicalStateUpdates";
    TempGuard tmp("servo");
    makeMinimalProject(tmp.path);

    makeRuntimeJson(tmp.path, R"({
        "schemaVersion": "1.0.0",
        "simulation": { "tickRateHz": 60 },
        "components": [
            {
                "instanceId": "servo_1",
                "componentId": "actuator.servo.sg90",
                "simulationModel": "servo",
                "pinNets": {}
            }
        ],
        "nets": []
    })");

    SimulationRuntime rt;
    rt.loadProject(tmp.path);
    rt.start();

    // Default servo angle should be 90°.
    {
        const auto snap = rt.snapshot();
        const auto it = std::find_if(snap.components.begin(), snap.components.end(),
            [](const auto& c) { return c.instanceId == "servo_1"; });
        EXPECT(it != snap.components.end());
        EXPECT(it->servo.has_value());
        EXPECT(it->servo->targetAngleDeg == 90.0);
    }

    // Inject servo angle via sensor injection.
    SensorInjection inj;
    inj.instanceId = "servo_1";
    inj.sensorType = "servo_angle_deg";
    inj.value      = 135.0;
    EXPECT(rt.injectSensorValue(inj).success);

    {
        const auto snap = rt.snapshot();
        const auto it = std::find_if(snap.components.begin(), snap.components.end(),
            [](const auto& c) { return c.instanceId == "servo_1"; });
        EXPECT(it->servo->targetAngleDeg == 135.0);
    }

    pass(testName);
}

// ── Test 11: Ultrasonic distance injection updates state ──────────────────────

static void testUltrasonicDistanceInjection() {
    const std::string testName = "UltrasonicDistanceInjection";
    TempGuard tmp("ultrasonic");
    makeMinimalProject(tmp.path);

    makeRuntimeJson(tmp.path, R"({
        "schemaVersion": "1.0.0",
        "simulation": { "tickRateHz": 60 },
        "components": [
            {
                "instanceId": "hcsr04_1",
                "componentId": "sensor.hcsr04.generic",
                "simulationModel": "ultrasonic",
                "pinNets": {}
            }
        ],
        "nets": []
    })");

    SimulationRuntime rt;
    rt.loadProject(tmp.path);
    rt.start();

    // Default distance = 100 cm.
    {
        const auto snap = rt.snapshot();
        const auto it = std::find_if(snap.components.begin(), snap.components.end(),
            [](const auto& c) { return c.instanceId == "hcsr04_1"; });
        EXPECT(it != snap.components.end());
        EXPECT(it->ultrasonic.has_value());
        EXPECT(it->ultrasonic->distanceCm == 100.0);
    }

    SensorInjection inj;
    inj.instanceId = "hcsr04_1";
    inj.sensorType = "distance_cm";
    inj.value      = 42.5;
    EXPECT(rt.injectSensorValue(inj).success);

    {
        const auto snap = rt.snapshot();
        const auto it = std::find_if(snap.components.begin(), snap.components.end(),
            [](const auto& c) { return c.instanceId == "hcsr04_1"; });
        EXPECT(it->ultrasonic->distanceCm == 42.5);
    }

    pass(testName);
}

// ── Test 12: Unsupported simulation model produces warning ────────────────────

static void testUnsupportedModelProducesWarning() {
    const std::string testName = "UnsupportedModelProducesWarning";
    TempGuard tmp("unknown_model");
    makeMinimalProject(tmp.path);

    makeRuntimeJson(tmp.path, R"({
        "schemaVersion": "1.0.0",
        "simulation": { "tickRateHz": 60 },
        "components": [
            {
                "instanceId": "mystery_1",
                "componentId": "peripheral.custom.unknown",
                "simulationModel": "lidar_360",
                "pinNets": {}
            }
        ],
        "nets": []
    })");

    SimulationRuntime rt;
    const auto lr = rt.loadProject(tmp.path);
    EXPECT(lr.success);

    const bool hasWarning = std::any_of(
        lr.diagnostics.begin(), lr.diagnostics.end(),
        [](const auto& d) {
            return d.severity == RuntimeDiagnosticSeverity::Warning &&
                   d.code == "runtime.unsupported_simulation_model";
        });
    EXPECT(hasWarning);

    // Component still exists but is marked unsupported.
    const auto snap = rt.snapshot();
    const auto it = std::find_if(snap.components.begin(), snap.components.end(),
        [](const auto& c) { return c.instanceId == "mystery_1"; });
    EXPECT(it != snap.components.end());
    EXPECT(it->supported == false);

    pass(testName);
}

// ── Test 13: Invalid runtime JSON handled cleanly ─────────────────────────────

static void testInvalidRuntimeJsonHandledCleanly() {
    const std::string testName = "InvalidRuntimeJsonHandledCleanly";
    TempGuard tmp("bad_json");
    makeMinimalProject(tmp.path);

    // Write malformed JSON.
    makeRuntimeJson(tmp.path, "{ this is not valid json !!!");

    SimulationRuntime rt;
    const auto result = rt.loadProject(tmp.path);

    EXPECT(!result.success);
    EXPECT(result.errorCode == "RUNTIME_JSON_PARSE_ERROR");
    EXPECT(!result.errorMessage.empty());

    // State should remain NotStarted after a failed load.
    const auto snap = rt.snapshot();
    EXPECT(snap.state == RuntimeState::NotStarted);

    pass(testName);
}

} // namespace

// ── main ──────────────────────────────────────────────────────────────────────

int main() {
    testLoadRuntimeConfig();
    testStartRuntime();
    testPauseResumeStop();
    testIllegalTransition();
    testTickAdvancesClockWhenRunning();
    testTickDoesNotAdvanceWhenPaused();
    testGpioHighPropagatesThroughNet();
    testLedStateUpdatesOnNetChange();
    testButtonInjectionUpdatesState();
    testServoLogicalStateUpdates();
    testUltrasonicDistanceInjection();
    testUnsupportedModelProducesWarning();
    testInvalidRuntimeJsonHandledCleanly();

    std::cout << "\nResults: " << gPassed << " passed, " << gFailed << " failed.\n";
    return gFailed == 0 ? 0 : 1;
}
