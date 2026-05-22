---
id: local-development
title: Local Development Setup
---

# Local Development Setup

How to set up a NexusSim development environment from scratch.

---

## Prerequisites

| Tool | Version | Notes |
|---|---|---|
| Node.js | 18+ | Use LTS |
| Rust | 1.78+ stable | `rustup install stable` |
| VS Build Tools 2022 | Latest | Required for Tauri on Windows |
| MSYS2 UCRT64 | Latest | Required for C++ daemon on Windows |
| CMake | 3.20+ | Via MSYS2: `pacman -S cmake` |
| g++ (UCRT64) | 12+ | Via MSYS2: `pacman -S mingw-w64-ucrt-x86_64-gcc` |

---

## 1. Clone and Install

```bash
git clone https://github.com/nexussim/nexussim.git
cd nexussim
npm install
```

---

## 2. Build the C++ Daemon

**Important**: Run from PowerShell, not Bash — the UCRT64 g++ must be on PATH.

```powershell
# Add UCRT64 to PATH in PowerShell session
$env:PATH = "C:\msys64\ucrt64\bin;" + $env:PATH

# Configure and build
cmake -S daemon -B daemon/build -G "Unix Makefiles" `
  -DCMAKE_C_COMPILER=gcc `
  -DCMAKE_CXX_COMPILER=g++

cmake --build daemon/build --parallel 4

# Verify tests pass
ctest --test-dir daemon/build --output-on-failure
```

The daemon binary is output to `daemon/build/nexussim_daemon.exe`.

---

## 3. Run the Desktop App

### Browser dev mode (no Tauri, mock daemon)

```bash
cd apps/desktop
echo "VITE_MOCK_DAEMON=true" > .env
npm run dev
# Opens http://localhost:1420
```

Features that require Tauri (folder picker, real daemon) will show degraded states in mock mode.

### Tauri dev mode (real daemon, native window)

```powershell
npm run -w apps/desktop tauri:dev
```

Tauri spawns the Vite dev server, then opens the native WebView2 window.
The daemon binary is located automatically from `daemon/build/`.

---

## 4. Run Tests

```powershell
# C++ daemon tests
ctest --test-dir daemon/build --output-on-failure

# TypeScript type check
npm run -w apps/desktop typecheck

# Frontend unit tests
npm run -w apps/desktop test

# Schema validation
npm run -w packages/schema test
```

---

## 5. Useful Commands

```bash
# Lint desktop app
npm run -w apps/desktop lint

# Format TypeScript
npm run format

# Validate component registry
npm run -w packages/component-registry validate

# Build for release
npm run -w apps/desktop tauri:build
```

---

## IDE Setup

Recommended: VS Code with:
- `rust-analyzer` extension
- `clangd` extension (for C++ daemon)
- `Tailwind CSS IntelliSense`
- `ESLint`
- `Prettier`

The repo includes `.vscode/` settings for path aliases and formatter configuration.

---

## Common Issues

### Daemon not found on `tauri:dev`

The Tauri bridge searches for `nexussim_daemon.exe` in:
1. Same folder as the app executable
2. `daemon/build/Debug/` (relative to repo root)
3. `daemon/build/Release/`
4. System `PATH`

Run `cmake --build daemon/build` first.

### `cargo check` fails with linker error

Install VS Build Tools 2022 with **C++ Build Tools** and **Windows 11 SDK** workloads. The MSVC linker is required for Tauri on Windows.

### PowerShell vs Bash for daemon build

g++ from MSYS2 UCRT64 only works correctly when invoked from PowerShell with `$env:PATH` set. Running CMake from Git Bash may pick up the wrong compiler.
