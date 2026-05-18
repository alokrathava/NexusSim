# Project Manifest Format (nexus.project.json)

Projects are stored as `nexus.project.json` in the project root.

## Schema

See `packages/schema/schemas/project.schema.json` for authoritative schema.

## Structure

```json
{
  "schemaVersion": "0.1.0",
  "project": {
    "id": "project-id",
    "name": "My Robot",
    "version": "0.1.0",
    "description": "ESP32 smart distance gate",
    "author": "Your Name",
    "createdAt": "2026-05-17T00:00:00Z",
    "modifiedAt": "2026-05-17T12:34:56Z"
  },
  "hardwareGraph": {
    "nodes": [ { "id": "esp32_1", "componentId": "board.esp32.devkit", "label": "Main Controller" } ],
    "connections": []
  },
  "physicalLayout": {
    "zones": [ { "id": "zone_1", "name": "Base", "layer": "bottom" } ],
    "placements": []
  },
  "firmware": {
    "bindings": []
  },
  "simulation": {
    "defaultScenario": "default",
    "timeScale": 1.0
  }
}
```

## Fields

### schemaVersion

Project schema version (semver). Current: `0.1.0`

### project

Project metadata:

- `id` — Unique project ID (kebab-case)
- `name` — Human-readable name
- `version` — Project version (semver)
- `description` — Project description
- `author` — Project author
- `createdAt` — ISO 8601 timestamp
- `modifiedAt` — ISO 8601 timestamp

### hardwareGraph

Hardware component graph:

- `nodes` — Component instances
- `connections` — Connections between nodes

### physicalLayout

Physical arrangement:

- `zones` — Physical zones (layers: bottom, middle, top, front, side, rear)
- `placements` — Component placements within zones

### firmware

Firmware configuration:

- `bindings` — Code-to-hardware bindings

### simulation

Simulation configuration:

- `defaultScenario` — Default simulation scenario
- `timeScale` — Simulation speed (1.0 = real-time)

## Validation

Project manifests are validated against the schema:

```bash
npm run validate
```

Invalid projects cannot be loaded.

## TODO

- [ ] Project migration logic for schema changes
- [ ] Project version upgrade mechanism
- [ ] Autosave intervals
- [ ] Version control integration
