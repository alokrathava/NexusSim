# SimulationRuntime

NexusSim's deterministic, local-first simulation loop for virtual hardware state.

---

## Architecture Position

```mermaid
flowchart TD
    PROJECT[ProjectEngine]
    REGISTRY[ComponentRegistryEngine]
    ELECTRICAL[ElectricalEngine]
    FIRMWARE[FirmwareEngine]
    RUNTIME[SimulationRuntime]
    DIAGNOSTICS[DiagnosticsEngine]
    EVENTS[Runtime Event Bus]
    STATE[Virtual Component State]

    PROJECT --> RUNTIME
    REGISTRY --> RUNTIME
    ELECTRICAL --> RUNTIME
    FIRMWARE --> RUNTIME
    RUNTIME --> EVENTS
    RUNTIME --> STATE
    RUNTIME --> DIAGNOSTICS
```

---

## Responsibilities

- Load `simulation/runtime.json` — net topology, component simulation models, tick rate.
- Deterministic simulation clock: ticks advance only when state is `Running`.
- GPIO digital high/low propagation across nets to all connected components.
- Virtual component state for LED, Button, Servo, DC Motor, Ultrasonic.
- Sensor injection: distance, button press/release, servo angle.
- Runtime diagnostics for unsupported simulation models.
- Structured event bus for state changes, pin changes, sensor updates.

---

## State Machine

```
NotStarted ──start()──► Running ──pause()──► Paused
                             ▲                  │
                             └────resume()───────┘
                             │
                          stop()
                             │
                             ▼
                           Stopped
```

Legal transitions:

| From         | Command  | To         |
|--------------|----------|------------|
| `NotStarted` | `start`  | `Running`  |
| `Running`    | `pause`  | `Paused`   |
| `Paused`     | `resume` | `Running`  |
| `Running`    | `stop`   | `Stopped`  |
| `Paused`     | `stop`   | `Stopped`  |

Any other transition returns `ILLEGAL_STATE_TRANSITION`.

---

## Runtime Config (`simulation/runtime.json`)

```json
{
  "schemaVersion": "1.0.0",
  "simulation": {
    "tickRateHz": 60,
    "deterministic": true
  },
  "components": [
    {
      "instanceId": "led_1",
      "componentId": "actuator.led.generic",
      "simulationModel": "led",
      "pinNets": { "A": "net_gpio5" }
    }
  ],
  "nets": [
    {
      "netId": "net_gpio5",
      "connections": [
        { "instanceId": "mcu_1", "pin": "GPIO5" },
        { "instanceId": "led_1", "pin": "A" }
      ]
    }
  ]
}
```

A missing `runtime.json` is valid — the runtime starts with defaults (60 Hz, no components).

---

## Simulation Models

| `simulationModel` | Component Type     | State Fields                          |
|-------------------|--------------------|---------------------------------------|
| `led`             | LED                | `on`, `brightness`                    |
| `button`          | Push button        | `pressed`                             |
| `servo`           | Servo motor        | `targetAngleDeg`                      |
| `dc_motor`        | DC motor           | `running`, `speed`, `forward`         |
| `ultrasonic`      | Distance sensor    | `distanceCm`                          |
| `generic`         | Any other          | Raw `digitalPins`, `analogPins`       |
| `unknown`         | Unrecognised       | `supported=false`, warning diagnostic |

---

## GPIO Net Propagation

When `setDigitalPin(pin, high)` is called:

1. Look up which `netId` the pin belongs to (from `pinNets` in the component config).
2. Set `netStates[netId] = high`.
3. Walk all `RuntimeNetConnection` entries on that net.
4. Update `digitalPins[conn.pin]` for every connected component.
5. Re-evaluate model-specific state (LED on/off, DC motor running/stopped).
6. Emit a `DigitalPinChanged` event.

Signal propagation is non-recursive: one net change → one pass over its connections. There is no cycle risk.

---

## Sensor Injection

| `sensorType`        | Effect                                        |
|---------------------|-----------------------------------------------|
| `distance_cm`       | Sets `ultrasonic.distanceCm`                  |
| `button_pressed`    | Sets `button.pressed = true`, propagates pin  |
| `button_released`   | Sets `button.pressed = false`, propagates pin |
| `servo_angle_deg`   | Sets `servo.targetAngleDeg`                   |

---

## C++ API

```cpp
// Load project
RuntimeLoadResult loadProject(const std::filesystem::path& projectRoot);

// Lifecycle
RuntimeCommandResult start();
RuntimeCommandResult pause();
RuntimeCommandResult resume();
RuntimeCommandResult stop();

// Clock
RuntimeTickResult tick();
RuntimeTickResult tickFor(std::chrono::milliseconds duration);

// Hardware interaction
RuntimeCommandResult setDigitalPin(const RuntimePinRef& pin, bool high);
RuntimeCommandResult injectSensorValue(const SensorInjection& injection);

// Read state
RuntimeStateSnapshot snapshot() const;
```

---

## CLI Commands

```bash
# Load project, start runtime, print snapshot
nexussim_daemon runtime-start "D:/Projects/TestRobot"

# Load project, print snapshot (NotStarted state)
nexussim_daemon runtime-snapshot "D:/Projects/TestRobot"

# Load project, start, tick for 1000ms, print snapshot
nexussim_daemon runtime-tick "D:/Projects/TestRobot" 1000
```

---

## Source Files

| File                                                           | Purpose                                      |
|----------------------------------------------------------------|----------------------------------------------|
| `include/nexussim/simulation/RuntimeTypes.hpp`                 | All shared types, enums, structs             |
| `include/nexussim/simulation/SimulationRuntime.hpp`            | Main runtime class header                    |
| `src/simulation/SimulationRuntime.cpp`                         | Full runtime implementation                  |
| `include/nexussim/simulation/SimulationRuntimeEngine.hpp`      | Engine-status shell (for `--engines` report) |
| `src/simulation/SimulationRuntimeEngine.cpp`                   | Delegates to `SimulationRuntime`             |
| `tests/simulation_runtime_tests.cpp`                           | 13 unit tests                                |

---

## Known MVP Limitations

- No PWM duty-cycle interpretation: servo angle set via `injectSensorValue` only.
- No analog pin state propagation.
- No UART/I2C/SPI/CAN simulation in MVP scope.
- No fault injection or battery drain simulation yet.
- Tick advances are bulk (no per-tick component event replay).
- No persistent runtime state save/load yet.

---

## Recommended Next Engine

**NetworkEngine** — Wi-Fi/MQTT/BLE simulation for IoT and embedded-Linux projects.
