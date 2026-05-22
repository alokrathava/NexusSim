// NexusSim Tauri command bridge.
//
// Security rules enforced here:
//   • Command name is validated against an allowlist before spawn.
//   • Args are passed as a discrete Vec<String> to Command::new() — no shell.
//   • No shell string concatenation anywhere in this file.
//   • Daemon is never exposed to the network; it is a local child process.

use std::env;
use std::path::PathBuf;
use std::process::Command;
use std::fs;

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
///
/// Search order:
///   1. Sibling of the running executable — covers production installs where
///      the daemon is bundled next to nexussim.exe via tauri externalBin.
///   2. Dev-tree paths derived from the exe location — covers `tauri dev` where
///      the exe lives at …/src-tauri/target/debug/nexussim.exe and the daemon
///      is built at the repo root under daemon/build/.
///   3. PATH lookup as a last resort.
fn daemon_binary_path() -> Result<PathBuf, DaemonError> {
    // ── 1. Production: daemon bundled next to the app exe ─────────────────────
    if let Ok(exe) = env::current_exe() {
        if let Some(exe_dir) = exe.parent() {
            for name in &["nexussim_daemon.exe", "nexussim_daemon"] {
                let p = exe_dir.join(name);
                if p.exists() {
                    return Ok(p);
                }
            }
        }
    }

    // ── 2. Development: exe is at …/src-tauri/target/<profile>/nexussim.exe ──
    // Walk up 4 levels to reach the repo root, then look for daemon/build/.
    if let Ok(exe) = env::current_exe() {
        // target/<profile>/ → target/ → src-tauri/ → desktop/ → apps/ → repo root
        let repo_root = exe
            .parent()                    // <profile>/
            .and_then(|p| p.parent())    // target/
            .and_then(|p| p.parent())    // src-tauri/
            .and_then(|p| p.parent())    // desktop/
            .and_then(|p| p.parent())    // apps/
            .and_then(|p| p.parent());   // repo root

        if let Some(root) = repo_root {
            let dev_candidates = [
                root.join("daemon/build/Debug/nexussim_daemon.exe"),
                root.join("daemon/build/Release/nexussim_daemon.exe"),
                root.join("daemon/build/nexussim_daemon.exe"),
                root.join("daemon/build/nexussim_daemon"),
            ];
            for p in &dev_candidates {
                if p.exists() {
                    return Ok(p.clone());
                }
            }
        }
    }

    // ── 3. PATH fallback ──────────────────────────────────────────────────────
    if let Ok(path) = which_daemon() {
        return Ok(path);
    }

    Err(DaemonError {
        code: "DAEMON_NOT_FOUND".into(),
        message: "nexussim_daemon not found. Either install it (add to PATH) or build \
                  the daemon with: cmake -S daemon -B daemon/build && cmake --build daemon/build"
            .into(),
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

/// Open a native folder browser dialog and return the selected path.
///
/// Windows implementation uses PowerShell's FolderBrowserDialog.
/// For cross-platform support, replace with tauri-plugin-dialog.
/// Returns None if the user cancels or on error.
#[tauri::command]
pub fn pick_folder() -> Option<String> {
    let script = concat!(
        "Add-Type -AssemblyName System.Windows.Forms; ",
        "$d = New-Object System.Windows.Forms.FolderBrowserDialog; ",
        "$d.Description = 'Select project location'; ",
        "$d.ShowNewFolderButton = $true; ",
        "if ($d.ShowDialog() -eq 'OK') { $d.SelectedPath }"
    );
    let output = Command::new("powershell")
        .args(["-NoProfile", "-NonInteractive", "-Command", script])
        .output()
        .ok()?;

    if output.status.success() {
        let path = String::from_utf8_lossy(&output.stdout)
            .trim()
            .to_string();
        if path.is_empty() { None } else { Some(path) }
    } else {
        None
    }
}

#[derive(serde::Serialize, Debug)]
pub struct ToolchainInfo {
    pub id: String,
    pub display_name: String,
    pub available: bool,
    pub version: Option<String>,
}

/// Detect installed development toolchains by running --version on each tool.
///
/// Returns the full list regardless of availability so the UI can show
/// "missing" states. Runs each probe sequentially; designed for one-shot
/// load on IDE startup, not polling.
#[tauri::command]
pub fn detect_toolchains() -> Vec<ToolchainInfo> {
    let tools: &[(&str, &str)] = &[
        ("git", "Git"),
        ("cmake", "CMake"),
        ("python", "Python 3"),
        ("platformio", "PlatformIO"),
        ("arduino-cli", "Arduino CLI"),
        ("gcc", "GCC"),
        ("clang", "Clang"),
    ];

    tools.iter().map(|(cmd, display)| {
        let result = Command::new(cmd)
            .arg("--version")
            .output();

        match result {
            Ok(out) if out.status.success() => {
                let raw = String::from_utf8_lossy(&out.stdout);
                let version = raw.lines().next().unwrap_or("").trim().to_string();
                ToolchainInfo {
                    id: cmd.to_string(),
                    display_name: display.to_string(),
                    available: true,
                    version: if version.is_empty() { None } else { Some(version) },
                }
            }
            _ => ToolchainInfo {
                id: cmd.to_string(),
                display_name: display.to_string(),
                available: false,
                version: None,
            },
        }
    }).collect()
}

/// Safely read a text file relative to a known project root.
///
/// Security rules:
///   • Both root and full path are canonicalized before comparison.
///   • Rejects any path that resolves outside the project root (traversal).
///   • Caps file size at 1 MiB.
///   • Refuses to read binary files by checking for null bytes.
#[tauri::command]
pub fn read_project_file(
    project_root: String,
    relative_path: String,
) -> Result<String, String> {
    let root = PathBuf::from(&project_root);
    let full = root.join(&relative_path);

    let canonical_root = fs::canonicalize(&root)
        .map_err(|e| format!("Invalid project root '{}': {}", project_root, e))?;
    let canonical_full = fs::canonicalize(&full)
        .map_err(|e| format!("File not found '{}': {}", relative_path, e))?;

    if !canonical_full.starts_with(&canonical_root) {
        return Err(format!(
            "Path traversal rejected: '{}' is outside the project root.",
            relative_path
        ));
    }

    let metadata = fs::metadata(&canonical_full)
        .map_err(|e| format!("Cannot stat file: {}", e))?;

    if metadata.len() > 1_048_576 {
        return Err(format!(
            "File too large ({} bytes). Maximum safe read is 1 MiB.",
            metadata.len()
        ));
    }

    let content = fs::read(&canonical_full)
        .map_err(|e| format!("Failed to read file: {}", e))?;

    if content.contains(&0u8) {
        return Err("File appears to be binary — refusing to read as text.".to_string());
    }

    String::from_utf8(content)
        .map_err(|e| format!("File is not valid UTF-8: {}", e))
}
