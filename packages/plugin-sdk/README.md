# @nexussim/plugin-sdk

NexusSim Plugin SDK (Placeholder for Future Plugin System)

## Status: Not Yet Implemented

This package contains **types only** for the future plugin system.

Do not implement plugin runtime yet.

## Future Plugin System

The plugin system will enable:

- Custom validation rules
- Hardware component definitions
- Build toolchain integration
- Simulator extensions
- UI customization

## Plugin Types

```typescript
type PluginType = 'toolchain' | 'validator' | 'component-provider' | 'simulator';
```

### Toolchain Plugin

Adds build tool support (PlatformIO, Arduino CLI, CMake, etc.)

### Validator Plugin

Adds custom validation rules

### Component Provider

Adds hardware component definitions

### Simulator Plugin

Extends simulation capabilities

## Plugin Manifest

```json
{
  "id": "my-plugin",
  "name": "My Plugin",
  "version": "1.0.0",
  "type": "validator",
  "permissions": ["read-project"],
  "main": "dist/index.js"
}
```

## Permissions

```typescript
type PluginPermission =
  | 'read-project'
  | 'write-project'
  | 'run-processes'
  | 'network-access';
```

Plugins must declare permissions before loading.

## Implementation Plan

1. Core engines must be stable first
2. Define plugin API contract
3. Implement plugin loader
4. Add permission system
5. Implement plugin marketplace discovery
6. Launch plugin platform

## TODO

- [ ] Plugin system design
- [ ] Plugin API specification
- [ ] Plugin loader implementation
- [ ] Permission system
- [ ] Plugin marketplace backend
- [ ] IDE plugin installation UI
