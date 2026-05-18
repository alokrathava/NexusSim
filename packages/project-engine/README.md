# Project Engine

The **Project Engine** is responsible for creating, opening, saving, validating, and managing local NexusSim project workspaces.

## Responsibilities

- Create new NexusSim projects with default folder structure
- Open existing projects and load manifests
- Save project manifests safely
- Validate project manifest structure
- Resolve and manage project workspace paths
- Generate default manifests with unique IDs and timestamps

## API

### `createProject(options: CreateProjectOptions): Promise<{ workspace: ProjectWorkspace; manifest: NexusProjectManifest }>`

Create a new NexusSim project.

```typescript
const { workspace, manifest } = await createProject({
  name: "My Robot",
  directory: "/path/to/my-robot",
  overwrite: false,
});
```

### `openProject(options: OpenProjectOptions): Promise<{ workspace: ProjectWorkspace; manifest: NexusProjectManifest }>`

Open an existing NexusSim project.

```typescript
const { workspace, manifest } = await openProject({
  directory: "/path/to/my-robot",
});
```

### `saveProject(options: SaveProjectOptions): Promise<void>`

Save a project manifest.

```typescript
await saveProject({
  directory: "/path/to/my-robot",
  manifest: updatedManifest,
});
```

### `validateProjectManifest(manifest: unknown): ProjectValidationResult`

Validate a manifest structure.

```typescript
const result = validateProjectManifest(data);
if (!result.valid) {
  console.error(result.problems);
}
```

### `resolveProjectPaths(directory: string): ProjectWorkspace`

Resolve all project workspace paths for a directory.

```typescript
const workspace = resolveProjectPaths("/path/to/my-robot");
```

## Error Handling

The Project Engine throws `ProjectEngineError` with specific error codes for expected failures:

- `INVALID_PROJECT_NAME` — Project name is empty or invalid
- `INVALID_PROJECT_DIRECTORY` — Project directory path is invalid
- `PROJECT_ALREADY_EXISTS` — Project already exists (use `overwrite: true`)
- `PROJECT_NOT_FOUND` — Project directory does not exist
- `MANIFEST_NOT_FOUND` — `nexus.project.json` not found
- `MANIFEST_INVALID_JSON` — JSON parse error
- `MANIFEST_VALIDATION_FAILED` — Manifest structure invalid
- `WORKSPACE_CREATE_FAILED` — Folder creation failed
- `PROJECT_SAVE_FAILED` — Unable to save manifest
- `PROJECT_OPEN_FAILED` — General project open error

## Workspace Structure

Creating a project generates:

```
my-project/
├── nexus.project.json          # Project manifest
├── hardware/                   # Hardware definitions and exports
├── physical/                   # Physical layout files
├── firmware/                   # Firmware and code files
├── simulation/                 # Simulation configurations
├── components/                 # Local component overrides
├── logs/                       # Project logs
└── .nexussim/
    └── cache/                  # Cache directory
```

## Design

The Project Engine is independent from:
- React/UI
- C++ daemon
- Tauri
- Cloud services
- Simulation logic

It uses only Node.js file-system APIs and works on all platforms (Windows, macOS, Linux).
