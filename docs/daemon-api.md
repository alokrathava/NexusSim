# NexusSim Daemon API (Future)

This document describes the planned API between the desktop app and the C++ daemon.

## Current Status

The daemon currently supports:
- CLI: `--health`, `--version`, `--help`

No HTTP/WebSocket server yet.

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
