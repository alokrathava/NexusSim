---
id: install
title: Install NexusSim
---

# Install NexusSim

NexusSim is a Tauri-based desktop app. It bundles a C++ simulation daemon and a React-based IDE shell.

---

## System Requirements

| Requirement | Minimum |
|---|---|
| OS | Windows 10/11 (primary), macOS 12+, Linux (future) |
| RAM | 8 GB |
| Storage | 2 GB |
| WebView2 | Pre-installed on Windows 11 |

---

## Alpha Build (Current)

NexusSim is in pre-release. To run it:

### Option A — Build from Source

```bash
# Clone the repository
git clone https://github.com/nexussim/nexussim.git
cd nexussim

# Install Node dependencies
npm install

# Build the C++ daemon (requires MSYS2 UCRT64 g++ on Windows)
# Run from PowerShell (not Bash) — see developer/local-development
cd daemon
cmake -B build -G "Unix Makefiles"
cmake --build build --parallel 4
cd ..

# Launch the desktop IDE
npm run -w apps/desktop tauri:dev
```

### Option B — GitHub Release Binary

Download the latest `.exe` / `.msi` from the [Releases page](https://github.com/nexussim/nexussim/releases).

---

## Toolchain Setup (Optional)

NexusSim can design, simulate, and validate **without firmware toolchains**. Firmware build and upload requires:

| Tool | Purpose | Install |
|---|---|---|
| PlatformIO | ESP32 / Arduino firmware | `pip install platformio` |
| Arduino CLI | Arduino firmware | [arduino.cc/downloads](https://arduino.cc/downloads) |
| CMake | Baremetal C++ firmware | [cmake.org](https://cmake.org) |

Toolchain status is shown in the **Toolchain Manager** panel inside the IDE.

---

## Next: Create a Project

→ [Create your first project](/getting-started/create-project)
