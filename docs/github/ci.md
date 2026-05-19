# GitHub Actions CI

NexusSim uses three GitHub Actions workflows:

---

## Workflows

### 1. `daemon-ci.yml` — Primary C++ CI (recommended)

**Trigger**: all branches and pull requests  
**Purpose**: Build and test the C++ daemon on Windows (MSYS2 UCRT64 GCC) and Ubuntu (GCC)

#### Jobs

| Job | OS | Build type | What it does |
|---|---|---|---|
| `daemon-build-test` | Windows, Ubuntu | Debug, Release | Configure → Build → Unit tests → E2E tests |
| `daemon-health-check` | Ubuntu | Release | Runs `--health`, `--version`, `--engines` |
| `daemon-static-analysis` | Ubuntu | N/A | Runs `cppcheck` (non-blocking) |
| `repo-sanity` | Ubuntu | N/A | Rejects committed build artifacts |

### 2. `cmake-multi-platform.yml` — Legacy multi-platform CI

**Trigger**: all branches and pull requests  
**Purpose**: Same as `daemon-ci.yml` — can be removed once `daemon-ci.yml` is verified stable

### 3. `ci.yml` — TypeScript CI

**Trigger**: all branches and pull requests  
**Purpose**: Type check, build, test, and validate TypeScript packages

---

## Running CI Locally

### Windows (MSYS2 UCRT64)

```bash
# Open MSYS2 UCRT64 shell
cmake -S daemon -B daemon/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build daemon/build --parallel 4
ctest --test-dir daemon/build --output-on-failure

# E2E only
ctest --test-dir daemon/build --output-on-failure -L E2E
```

### Ubuntu / macOS

```bash
cmake -S daemon -B daemon/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build daemon/build --parallel 4
ctest --test-dir daemon/build --output-on-failure
```

---

## CI Requirements

- C++20 minimum
- CMake 3.20 minimum
- Ninja build system
- No Visual Studio MSVC — use GCC via MSYS2 on Windows
- No network access required during build or tests
- No elevated privileges required
- Tests clean up temp directories automatically

---

## Security Properties

- CI does **not** publish releases or push to any registry
- CI does **not** require secrets for the daemon build/test phase
- CI workflow permissions are read-only (`contents: read`, `pull-requests: read`)
- Static analysis job is `continue-on-error: true` so it does not block merges while rules are tuned

---

## Troubleshooting

### Build fails on Windows in CI

- Confirm the `msys2/setup-msys2@v2` step ran and installed `mingw-w64-ucrt-x86_64-gcc`
- Use `shell: msys2 {0}` for all CMake and CTest steps on Windows
- Do not use `shell: bash` on Windows — it will use Git Bash and miss the UCRT64 PATH

### Tests fail in CI but pass locally

- Temp directory paths may differ — avoid hardcoded paths in tests
- File permission differences — use `std::error_code` overloads for all filesystem ops
- Race conditions in temp file cleanup — use RAII `TempGuard` consistently
