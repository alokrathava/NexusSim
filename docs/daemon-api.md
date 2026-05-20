# NexusSim Daemon API (Future)

This document describes the planned API between the desktop app and the C++ daemon.

## Current Status

The daemon is fully implemented as a CLI. All engine operations are available as
subcommands. No HTTP/WebSocket server yet — the Tauri bridge will either spawn
the daemon as a subprocess and parse JSON output, or use a future HTTP layer.

### Available CLI Commands

```bash
# Meta
nexussim_daemon --health
nexussim_daemon --version
nexussim_daemon --help [--json]
nexussim_daemon --engines

# Project
nexussim_daemon create-project  <path> <name>
nexussim_daemon open-project    <path>
nexussim_daemon validate-project <path>
nexussim_daemon save-project    <path>

# Component registry
nexussim_daemon list-components   [--registry <path>]
nexussim_daemon search-components <query> [--registry <path>]
nexussim_daemon lookup-component  <id>    [--registry <path>]

# Electrical
nexussim_daemon validate-electrical <path> [--registry <path>] [--json]
nexussim_daemon schematic-info      <path>
nexussim_daemon save-schematic      <path>

# Power
nexussim_daemon analyze-power  <path> [--registry <path>] [--json]
nexussim_daemon validate-power <path> [--registry <path>] [--json]
nexussim_daemon power-info     <path>

# Physical layout
nexussim_daemon validate-layout <path> [--json]
nexussim_daemon layout-info     <path>
nexussim_daemon save-layout     <path>

# Validation aggregator  ← runs all engines, feeds DiagnosticsEngine
nexussim_daemon validate-all    <path> [--registry <path>] [--json]

# Diagnostics
nexussim_daemon diagnostics         <path>
nexussim_daemon diagnostics-summary <path> [--json]
nexussim_daemon clear-diagnostics   <path>

# Simulation runtime
nexussim_daemon runtime-start <path>
nexussim_daemon runtime-tick  <path>  [--ticks N]
nexussim_daemon runtime-reset <path>

# Network
nexussim_daemon validate-network <path> [--json]
nexussim_daemon network-info     <path>
nexussim_daemon save-network     <path>

# Firmware
nexussim_daemon firmware-info     <path>
nexussim_daemon validate-firmware <path> [--json]
nexussim_daemon build-plan        <path>

# Plugins
nexussim_daemon list-plugins     <path>
nexussim_daemon validate-plugins <path> [--json]
nexussim_daemon plugin-info      <path> <plugin-id>

# MCP server
nexussim_daemon mcp-call     <method> <params-json>
nexussim_daemon mcp-tools
nexussim_daemon mcp-resources
nexussim_daemon mcp-info

# Import/export
nexussim_daemon export-project      <path> <dest>  [--overwrite]
nexussim_daemon import-project      <archive> <dest>
nexussim_daemon export-diagnostics  <path> <dest>
nexussim_daemon export-components   <path> <dest>
```

All commands accept `--json` to emit a structured JSON result instead of plain text.
Exit code 1 if any Fatal or Error diagnostic is present; 0 otherwise.

## Planned API

### Health Check

```
GET /health
```

Response:

```json
{
  "status": "ok",
  "service": "nexussim-daemon",
  "version": "0.1.0"
}
```

### Project Loading

```
POST /project/load
Body: { "projectPath": "/path/to/nexus.project.json" }
```

Response:

```json
{
  "project": { ... },
  "problems": [ ... ]
}
```

### Simulation Control

```
POST /simulation/start
POST /simulation/pause
POST /simulation/stop
POST /simulation/reset
```

### Query Simulation State

```
GET /simulation/state
```

Response:

```json
{
  "running": false,
  "paused": false,
  "clock": 0.0,
  "nodeStates": { ... },
  "problems": [ ... ]
}
```

### GPIO Operations

```
GET  /gpio/:nodeId/:pinId/read
POST /gpio/:nodeId/:pinId/write
Body: { "value": 1 }
```

### Problems

```
GET /problems
```

Response:

```json
{
  "problems": [ ... ],
  "errorCount": 2,
  "warningCount": 5,
  "infoCount": 0,
  "hintCount": 3
}
```

### Telemetry

```
GET /ws/telemetry
```

WebSocket stream of:

```json
{
  "type": "gpio_change|pwm_change|sensor_value|log_message",
  "nodeId": "...",
  "pinId": "...",
  "value": 1,
  "timestamp": 1234567890
}
```

## Security

- Bind to `127.0.0.1` only (local-only)
- Validate all inputs
- No arbitrary command execution
- No secret logging
- Session tokens for future (if needed)

## TODO

- [ ] HTTP server implementation
- [ ] Request validation
- [ ] Error handling
- [ ] Telemetry protocol
- [ ] API documentation (OpenAPI)
