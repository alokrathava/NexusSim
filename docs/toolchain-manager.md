# Toolchain / Build Engine

Compiler, build tool, and environment detection and management.

## Status

TODO(nexussim-mvp) — Not yet implemented.

## Purpose

Detect available build tools and provide clear health status.

NexusSim should not require users to install everything upfront. Instead, it should:

1. Detect what's available
2. Show clear status
3. Offer to download/install missing tools (future)

## Detection

### C/C++

- [ ] GCC (gcc, g++, g++-arm-*)
- [ ] Clang (clang, clang++)
- [ ] MSVC (Visual Studio)

### Build Systems

- [ ] CMake
- [ ] Ninja
- [ ] Make

### Embedded Toolchains

- [ ] PlatformIO (pio)
- [ ] Arduino CLI (arduino-cli)
- [ ] ESP-IDF (esptool, idf_py)
- [ ] ARM GCC (arm-none-eabi-gcc)

### Python

- [ ] Python 3.8+
- [ ] venv
- [ ] pip

### Code Analysis

- [ ] clangd (C/C++)
- [ ] pyright (Python)
- [ ] clang-tidy

### Formatting

- [ ] clang-format
- [ ] black (Python)
- [ ] isort (Python)

## Toolchain Health Dashboard

Show in IDE:

```
C/C++ Toolchain
  GCC: ✓ Available (13.1.0)
  Clang: ✗ Not found
  CMake: ✓ Available (3.27.0)
  Ninja: ✓ Available (1.11.0)

Embedded Tools
  PlatformIO: ✓ Available
  Arduino CLI: ✗ Not found
  ESP-IDF: ✗ Not found

Code Analysis
  clangd: ✓ Available (15.0.0)
  clang-tidy: ✓ Available
  pyright: ✓ Available (1.1.300)

Python
  Python: ✓ Available (3.11.0)
  venv: ✓ Available
```

## Build Workflow

1. Detect available tools
2. Show toolchain status
3. Validate project build config
4. Run appropriate build command
5. Parse build output
6. Report diagnostics

## TODO

- [ ] Implement toolchain detection
- [ ] Implement build system integration
- [ ] Implement diagnostics parsing
- [ ] Implement tool installation UI (future)
