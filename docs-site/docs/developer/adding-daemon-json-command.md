---
id: adding-daemon-json-command
title: Adding a Daemon JSON Command
---

# Adding a Daemon JSON Command

How to add a new command that the UI can call via the daemon adapter.

---

## 1. Implement in C++ Daemon

Add a new subcommand handler in `daemon/src/`. For example, a `get-board-info` command:

```cpp
// daemon/src/main.cpp (or appropriate entry point)
if (command == "get-board-info") {
    auto result = project_engine.get_board_info(project_path);
    if (json_mode) {
        std::cout << result.to_json() << std::endl;
    } else {
        std::cout << result.to_string() << std::endl;
    }
    return 0;
}
```

The `--json` flag is passed by the Tauri bridge when `jsonMode: true`.

**JSON output must match the `DaemonResult<T>` envelope:**

```json
{
  "success": true,
  "command": "get-board-info",
  "data": { "boardId": "esp32-devkit", "pins": 38 },
  "errors": []
}
```

---

## 2. Add C++ Tests

Every new command needs a test in `daemon/tests/`:

```cpp
TEST(BoardInfoTest, ReturnsCorrectPinCount) {
    // Test via CLI JSON output
    auto result = run_daemon_json("get-board-info", {"path/to/project"});
    EXPECT_TRUE(result["success"].get<bool>());
    EXPECT_EQ(result["data"]["pins"].get<int>(), 38);
}
```

Run: `ctest --test-dir daemon/build --output-on-failure`

---

## 3. Add to Tauri Allowlist

In `apps/desktop/src-tauri/commands.rs`, add the command to the `ALLOWED` list:

```rust
const ALLOWED: &[&str] = &[
    // ... existing ...
    "get-board-info",   // add here
];
```

---

## 4. Add to JSON-Native Set (if applicable)

In `apps/desktop/src/services/daemon/daemonClient.ts`, if the command returns JSON:

```typescript
const JSON_NATIVE_COMMANDS = new Set([
  // ... existing ...
  "get-board-info",  // add here
])
```

---

## 5. Add TypeScript Type

In `apps/desktop/src/services/daemon/daemonTypes.ts`:

```typescript
export interface BoardInfoData {
  boardId: string
  pins: number
  flashSize?: number
}
```

---

## 6. Add Adapter Function

In `apps/desktop/src/services/daemon/daemonCommands.ts`:

```typescript
/** @experimental or JSON-native, whichever applies */
export async function getBoardInfo(
  projectPath: string,
): Promise<DaemonResult<BoardInfoData>> {
  if (isMockMode()) {
    return makeSuccessResult("get-board-info", { boardId: "esp32-devkit", pins: 38 }, true)
  }
  return invokeDaemon<BoardInfoData>("get-board-info", [projectPath])
}
```

---

## 7. Use in a Panel

```typescript
// Inside a React component or hook:
const result = await getBoardInfo(activeProjectPath)
if (result.success && result.data) {
  setBoardInfo(result.data)
} else {
  setError(result.errors[0]?.message ?? "Failed to get board info")
}
```

---

## Non-JSON Commands

If your command outputs human-readable text (not JSON), mark it `@experimental`, do NOT add it to `JSON_NATIVE_COMMANDS`, and return `data: string` (the raw stdout). Upgrade to JSON-native in a follow-up task.
