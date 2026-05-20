// NexusSim Tauri command bridge — reference implementation.
//
// Status: forward reference. Requires Tauri scaffolding (Cargo.toml,
// tauri.conf.json, src-tauri/main.rs) before this file compiles.
//
// Wire into main.rs like this:
//
//   tauri::Builder::default()
//     .invoke_handler(tauri::generate_handler![invoke_daemon])
//     .run(tauri::generate_context!())
//     .expect("error while running tauri application");
//
// Security rules enforced here:
//   • Command name is validated against an allowlist before spawn.
//   • Args are passed as a discrete Vec<String> to Command::new() — no shell.
//   • No shell string concatenation anywhere in this file.
//   • Daemon is never exposed to the network; it is a local child process.

use std::path::PathBuf;
use std::process::Command;

#[derive(serde::Serialize, Debug)]
pub struct DaemonResponse {
    pub stdout: String,
    pub exit_code: i32,
}

#[derive(serde::Serialize, Debug)]
pub struct DaemonError {
    pub code: String,
    pub message: String,
}

/// Locate the nexussim_daemon binary.
/// Development: checks known CMake build output paths.
/// Production: binary should be bundled adjacent to the app or in PATH.
fn daemon_binary_path() -> Result<PathBuf, DaemonError> {
    // Relative to the Tauri app's working directory in development.
    let candidates = [
        "../../daemon/build/Debug/nexussim_daemon.exe",
        "../../daemon/build/nexussim_daemon.exe",
        "../../daemon/build/nexussim_daemon",
        "nexussim_daemon.exe",
        "nexussim_daemon",
    ];

    for candidate in &candidates {
        let path = PathBuf::from(candidate);
        if path.exists() {
            return Ok(path);
        }
    }

    // Fall back to PATH lookup.
    if let Ok(path) = which_daemon() {
        return Ok(path);
    }

    Err(DaemonError {
        code: "DAEMON_NOT_FOUND".into(),
        message: "nexussim_daemon binary not found. Build the daemon with 'cmake --build daemon/build' first.".into(),
    })
}

fn which_daemon() -> Result<PathBuf, ()> {
    let output = Command::new("where")
        .arg("nexussim_daemon")
        .output()
        .or_else(|_| Command::new("which").arg("nexussim_daemon").output())
        .map_err(|_| ())?;

    if output.status.success() {
        let path_str = String::from_utf8_lossy(&output.stdout)
            .lines()
            .next()
            .unwrap_or("")
            .trim()
            .to_string();
        if !path_str.is_empty() {
            return Ok(PathBuf::from(path_str));
        }
    }
    Err(())
}

/// Allowlist of accepted daemon commands. Anything not in this list is rejected
/// before spawn. This prevents an injection pathway if the command name were
/// somehow influenced by external input.
fn validate_command(command: &str) -> Result<(), DaemonError> {
    const ALLOWED: &[&str] = &[
        "--health",
        "--engines",
        "--version",
        "create-project",
        "open-project",
        "validate-project",
        "list-components",
        "search-components",
        "show-component",
        "validate-components",
        "validate-electrical",
        "list-electrical-components",
        "list-nets",
        "analyze-power",
        "validate-power",
        "power-report",
        "validate-all",
        "diagnostics",
        "diagnostics-summary",
        "clear-diagnostics",
        "detect-firmware",
        "firmware-targets",
        "build-firmware",
        "runtime-start",
        "runtime-snapshot",
        "runtime-tick",
        "validate-network",
        "network-topology",
        "network-path",
        "list-plugins",
        "discover-plugins",
        "validate-plugins",
        "mcp-list-tools",
        "mcp-list-resources",
        "mcp-call",
        "mcp-read-resource",
        "export-project",
        "import-project",
        "export-diagnostics",
    ];

    if ALLOWED.contains(&command) {
        Ok(())
    } else {
        Err(DaemonError {
            code: "UNKNOWN_COMMAND".into(),
            message: format!("'{}' is not a recognised daemon command.", command),
        })
    }
}

/// Tauri command — safely invokes nexussim_daemon with explicit args.
///
/// Called from TypeScript via:
///   invoke("invoke_daemon", { command, args, jsonMode })
///
/// The Rust layer:
///   1. Validates the command name against the allowlist.
///   2. Locates the daemon binary.
///   3. Spawns the process with Command::new() + discrete .arg() calls — never
///      a shell string or Command::new("sh").
///   4. Returns stdout and the exit code.
///
/// The TypeScript layer (daemonClient.ts) is responsible for JSON parsing and
/// result shaping.
#[tauri::command]
pub fn invoke_daemon(
    command: String,
    args: Vec<String>,
    json_mode: bool,
) -> Result<DaemonResponse, DaemonError> {
    validate_command(&command)?;

    let binary = daemon_binary_path()?;

    let mut cmd = Command::new(&binary);
    cmd.arg(&command);

    // Each arg is a discrete process argument — no shell interpretation occurs.
    for arg in &args {
        cmd.arg(arg);
    }

    if json_mode {
        cmd.arg("--json");
    }

    let output = cmd.output().map_err(|e| DaemonError {
        code: "INVOKE_FAILED".into(),
        message: format!("Failed to spawn nexussim_daemon: {}", e),
    })?;

    let stdout = String::from_utf8_lossy(&output.stdout).to_string();
    let exit_code = output.status.code().unwrap_or(-1);

    Ok(DaemonResponse { stdout, exit_code })
}
