# NexusSim C++ Daemon

The simulation authority backend for NexusSim.

## Purpose

The daemon is responsible for:

- Hardware graph runtime state
- Simulation clock and event loop
- GPIO/PWM/UART/I2C/SPI/CAN simulation
- Electrical estimation and validation
- Thermal estimation
- Telemetry streaming
- Local API endpoints

The daemon **owns runtime state**. The React frontend is read-only during simulation.

## Build

```bash
cd daemon
cmake -B build
cmake --build build
```

## Run

```bash
# Show version
./build/nexussim_daemon --version

# Show health
./build/nexussim_daemon --health

# Show help
./build/nexussim_daemon --help
```

## Test

```bash
ctest --test-dir build --output-on-failure
```

## Current Status

- [x] CMake build system
- [x] Version constants
- [x] CLI skeleton
- [x] Health check endpoint (JSON output)
- [x] Smoke test
- [ ] TODO(nexussim-mvp): HTTP server
- [ ] TODO(nexussim-mvp): WebSocket telemetry
- [ ] TODO(nexussim-mvp): Hardware graph engine
- [ ] TODO(nexussim-mvp): Simulation runtime
- [ ] TODO(nexussim-mvp): Electrical validation
- [ ] TODO(nexussim-mvp): Thermal estimation

## Architecture Notes

- C++20 minimum
- No external dependencies yet (to keep builds clean)
- RAII and strong typing throughout
- All APIs must be documented
- Tests for all engines before merging

## Future Features

Planned features:

1. **Project Loading** — Load nexus.project.json
2. **Hardware Graph Runtime** — In-memory component graph
3. **Simulation Loop** — GPIO/PWM/UART/I2C simulation
4. **Electrical Rules** — Validation and estimation
5. **Thermal Rules** — Heat calculation and warning
6. **Telemetry** — Stream GPIO/PWM/sensor values to frontend
7. **Local API** — HTTP endpoints + WebSocket
8. **Diagnostics** — Problem generation
9. **Code Analysis** — Integration with clangd/pyright

## API Design (Future)

Planned endpoints:

```text
GET  /health                      Health check
POST /project/load                Load project
GET  /project/current             Get current project
POST /simulation/start             Start simulation
POST /simulation/pause             Pause
POST /simulation/stop              Stop
POST /simulation/reset             Reset to t=0
GET  /simulation/state             Get current state
GET  /problems                     List all problems
POST /gpio/:nodeId/:pinId/write    Write GPIO value
GET  /gpio/:nodeId/:pinId/read     Read GPIO value
GET  /ws/telemetry                WebSocket telemetry stream
```

More endpoints will be designed as engines are implemented.
