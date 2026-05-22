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

// ── Project tree ─────────────────────────────────────────────────────────────

/// One node in the filesystem tree returned by read_project_tree.
#[derive(serde::Serialize, Debug)]
pub struct FsNode {
    pub name: String,
    /// Relative path from the project root, always forward-slash separated.
    pub relative_path: String,
    /// "file" or "dir"
    pub kind: String,
    pub children: Vec<FsNode>,
}

const SKIP_DIRS: &[&str] = &[
    ".git", "node_modules", "target", "build", "dist",
    ".venv", "__pycache__", ".cache", ".next", "out",
];

fn walk_tree(dir: &std::path::Path, root: &std::path::Path, depth: u8) -> Vec<FsNode> {
    if depth == 0 {
        return vec![];
    }
    let mut entries: Vec<fs::DirEntry> = match fs::read_dir(dir) {
        Ok(rd) => rd.filter_map(|e| e.ok()).collect(),
        Err(_) => return vec![],
    };

    // Sort: directories first, then files, each group alphabetically.
    entries.sort_by(|a, b| {
        let a_dir = a.file_type().map(|t| t.is_dir()).unwrap_or(false);
        let b_dir = b.file_type().map(|t| t.is_dir()).unwrap_or(false);
        match (a_dir, b_dir) {
            (true, false) => std::cmp::Ordering::Less,
            (false, true) => std::cmp::Ordering::Greater,
            _ => {
                let a_n = a.file_name().to_string_lossy().to_lowercase();
                let b_n = b.file_name().to_string_lossy().to_lowercase();
                a_n.cmp(&b_n)
            }
        }
    });

    let mut nodes = vec![];
    for entry in entries {
        let path = entry.path();
        let name = entry.file_name().to_string_lossy().to_string();

        // Skip hidden entries (dot-files / dot-dirs).
        if name.starts_with('.') {
            continue;
        }

        let is_dir = entry.file_type().map(|t| t.is_dir()).unwrap_or(false);

        if is_dir && SKIP_DIRS.contains(&name.as_str()) {
            continue;
        }

        let relative_path = path
            .strip_prefix(root)
            .map(|p| p.to_string_lossy().replace('\\', "/"))
            .unwrap_or_else(|_| name.clone());

        if is_dir {
            let children = walk_tree(&path, root, depth - 1);
            nodes.push(FsNode {
                name,
                relative_path,
                kind: "dir".to_string(),
                children,
            });
        } else {
            nodes.push(FsNode {
                name,
                relative_path,
                kind: "file".to_string(),
                children: vec![],
            });
        }
    }
    nodes
}

/// Walk the project root directory and return a structured filesystem tree.
///
/// Security rules:
///   • Root is canonicalized before walking — no symlink escapes.
///   • Hidden entries (dot-prefix) are excluded.
///   • Noise directories (node_modules, .git, target, …) are excluded.
///   • Recursion is capped at 8 levels to prevent runaway traversal.
#[tauri::command]
pub fn read_project_tree(project_root: String) -> Result<FsNode, String> {
    let root = PathBuf::from(&project_root);
    let canonical_root = fs::canonicalize(&root)
        .map_err(|e| format!("Invalid project root '{}': {}", project_root, e))?;

    if !canonical_root.is_dir() {
        return Err(format!("'{}' is not a directory.", project_root));
    }

    let name = canonical_root
        .file_name()
        .map(|n| n.to_string_lossy().to_string())
        .unwrap_or_else(|| project_root.clone());

    let children = walk_tree(&canonical_root, &canonical_root, 8);

    Ok(FsNode {
        name,
        relative_path: ".".to_string(),
        kind: "dir".to_string(),
        children,
    })
}

// ── Git integration ──────────────────────────────────────────────────────────

#[derive(serde::Serialize, Debug)]
pub struct GitFileChange {
    pub path: String,
    /// One of: "M" (modified), "A" (added), "D" (deleted), "R" (renamed), "?" (untracked)
    pub status: String,
    pub staged: bool,
}

#[derive(serde::Serialize, Debug)]
pub struct GitCommitEntry {
    pub hash: String,
    pub message: String,
    pub author: String,
    pub date: String,
}

#[derive(serde::Serialize, Debug)]
pub struct GitStatusResult {
    pub changes: Vec<GitFileChange>,
    pub branch: String,
    pub branches: Vec<String>,
}

/// Canonicalize a project root path, returning a user-friendly error on failure.
fn canonical_root(project_root: &str) -> Result<PathBuf, String> {
    fs::canonicalize(project_root)
        .map_err(|e| format!("Invalid project root '{}': {}", project_root, e))
}

/// Reject any relative path that contains `..` to block directory traversal.
fn reject_traversal(relative_path: &str) -> Result<(), String> {
    if relative_path.contains("..") {
        return Err(format!(
            "Path traversal rejected: '{}'",
            relative_path
        ));
    }
    Ok(())
}

/// Run `git status --porcelain` and return staged/unstaged file changes plus
/// branch information.
///
/// Security: git is invoked via `Command::new("git")` with discrete args and
/// `git -C <root>` — no shell involvement. The root is canonicalized first.
#[tauri::command]
pub fn git_status(project_root: String) -> Result<GitStatusResult, String> {
    let root = canonical_root(&project_root)?;
    let root_str = root.to_string_lossy();

    let status_out = Command::new("git")
        .args(["-C", &root_str, "status", "--porcelain"])
        .output()
        .map_err(|e| format!("Failed to run git: {}", e))?;

    if !status_out.status.success() && status_out.stdout.is_empty() {
        let stderr = String::from_utf8_lossy(&status_out.stderr);
        return Err(format!("git status: {}", stderr.trim()));
    }

    let mut changes: Vec<GitFileChange> = Vec::new();
    let status_text = String::from_utf8_lossy(&status_out.stdout);

    for line in status_text.lines() {
        if line.len() < 3 {
            continue;
        }
        let x = line.chars().nth(0).unwrap_or(' ');
        let y = line.chars().nth(1).unwrap_or(' ');
        let path_part = &line[3..];

        // Renames in porcelain v1 appear as "old -> new"; take the new path.
        let path = if path_part.contains(" -> ") {
            path_part
                .splitn(2, " -> ")
                .nth(1)
                .unwrap_or(path_part)
                .trim_matches('"')
                .to_string()
        } else {
            path_part.trim_matches('"').to_string()
        };

        // Untracked files show as "??"
        if x == '?' && y == '?' {
            changes.push(GitFileChange {
                path,
                status: "?".to_string(),
                staged: false,
            });
            continue;
        }

        // Staged change (index column)
        if x != ' ' && x != '?' {
            let status = match x {
                'M' => "M",
                'A' => "A",
                'D' => "D",
                'R' | 'C' => "R",
                _ => "M",
            };
            changes.push(GitFileChange {
                path: path.clone(),
                status: status.to_string(),
                staged: true,
            });
        }

        // Unstaged change (worktree column) — can coexist with the staged entry
        if y != ' ' && y != '?' {
            let status = match y {
                'M' => "M",
                'A' => "A",
                'D' => "D",
                'R' | 'C' => "R",
                _ => "M",
            };
            changes.push(GitFileChange {
                path,
                status: status.to_string(),
                staged: false,
            });
        }
    }

    // Current branch
    let branch_out = Command::new("git")
        .args(["-C", &root_str, "branch", "--show-current"])
        .output()
        .ok();
    let branch = branch_out
        .and_then(|o| String::from_utf8(o.stdout).ok())
        .map(|s| s.trim().to_string())
        .filter(|s| !s.is_empty())
        .unwrap_or_else(|| "HEAD".to_string());

    // All local branches
    let branches_out = Command::new("git")
        .args(["-C", &root_str, "branch", "--list"])
        .output()
        .ok();
    let branches: Vec<String> = branches_out
        .and_then(|o| String::from_utf8(o.stdout).ok())
        .map(|s| {
            s.lines()
                .map(|l| l.trim_start_matches('*').trim().to_string())
                .filter(|s| !s.is_empty())
                .collect()
        })
        .unwrap_or_else(|| vec![branch.clone()]);

    Ok(GitStatusResult {
        changes,
        branch,
        branches,
    })
}

/// Return the 20 most recent commits with hash, subject, author, and date.
///
/// Fields are separated by ASCII unit separator (0x1F) to safely handle
/// commit messages that contain commas or other punctuation.
#[tauri::command]
pub fn git_log(project_root: String) -> Result<Vec<GitCommitEntry>, String> {
    let root = canonical_root(&project_root)?;
    let root_str = root.to_string_lossy();
    let fmt = "%H\x1f%s\x1f%an\x1f%as";

    let out = Command::new("git")
        .args([
            "-C", &root_str,
            "log",
            &format!("--pretty=format:{}", fmt),
            "-n", "20",
        ])
        .output()
        .map_err(|e| format!("Failed to run git log: {}", e))?;

    let text = String::from_utf8_lossy(&out.stdout);
    let commits = text
        .lines()
        .filter_map(|line| {
            // splitn(4) so a \x1f in the subject doesn't split incorrectly
            let parts: Vec<&str> = line.splitn(4, '\x1f').collect();
            if parts.len() < 4 {
                return None;
            }
            let hash = &parts[0];
            let short_hash = &hash[..hash.len().min(7)];
            Some(GitCommitEntry {
                hash: short_hash.to_string(),
                message: parts[1].to_string(),
                author: parts[2].to_string(),
                date: parts[3].to_string(),
            })
        })
        .collect();

    Ok(commits)
}

/// Stage a single file (`git add -- <path>`).
#[tauri::command]
pub fn git_stage(project_root: String, relative_path: String) -> Result<(), String> {
    reject_traversal(&relative_path)?;
    let root = canonical_root(&project_root)?;
    let root_str = root.to_string_lossy();

    let out = Command::new("git")
        .args(["-C", &root_str, "add", "--", &relative_path])
        .output()
        .map_err(|e| format!("git add failed: {}", e))?;

    if out.status.success() {
        Ok(())
    } else {
        Err(String::from_utf8_lossy(&out.stderr).trim().to_string())
    }
}

/// Unstage a single file (`git restore --staged -- <path>`).
#[tauri::command]
pub fn git_unstage(project_root: String, relative_path: String) -> Result<(), String> {
    reject_traversal(&relative_path)?;
    let root = canonical_root(&project_root)?;
    let root_str = root.to_string_lossy();

    let out = Command::new("git")
        .args(["-C", &root_str, "restore", "--staged", "--", &relative_path])
        .output()
        .map_err(|e| format!("git restore failed: {}", e))?;

    if out.status.success() {
        Ok(())
    } else {
        Err(String::from_utf8_lossy(&out.stderr).trim().to_string())
    }
}

/// Stage all changes (`git add -A`).
#[tauri::command]
pub fn git_stage_all(project_root: String) -> Result<(), String> {
    let root = canonical_root(&project_root)?;
    let root_str = root.to_string_lossy();

    let out = Command::new("git")
        .args(["-C", &root_str, "add", "-A"])
        .output()
        .map_err(|e| format!("git add -A failed: {}", e))?;

    if out.status.success() {
        Ok(())
    } else {
        Err(String::from_utf8_lossy(&out.stderr).trim().to_string())
    }
}

/// Unstage all changes (`git restore --staged .`).
#[tauri::command]
pub fn git_unstage_all(project_root: String) -> Result<(), String> {
    let root = canonical_root(&project_root)?;
    let root_str = root.to_string_lossy();

    let out = Command::new("git")
        .args(["-C", &root_str, "restore", "--staged", "."])
        .output()
        .map_err(|e| format!("git restore --staged . failed: {}", e))?;

    if out.status.success() {
        Ok(())
    } else {
        Err(String::from_utf8_lossy(&out.stderr).trim().to_string())
    }
}

/// Create a commit with the given message (`git commit -m <message>`).
///
/// The message is passed as a single discrete process argument — no shell
/// interpolation. Returns git's stdout on success.
#[tauri::command]
pub fn git_commit(project_root: String, message: String) -> Result<String, String> {
    if message.trim().is_empty() {
        return Err("Commit message must not be empty.".to_string());
    }
    let root = canonical_root(&project_root)?;
    let root_str = root.to_string_lossy();

    let out = Command::new("git")
        .args(["-C", &root_str, "commit", "-m", &message])
        .output()
        .map_err(|e| format!("git commit failed: {}", e))?;

    let stdout = String::from_utf8_lossy(&out.stdout).to_string();
    if out.status.success() {
        Ok(stdout)
    } else {
        let stderr = String::from_utf8_lossy(&out.stderr).trim().to_string();
        Err(if stderr.is_empty() { stdout } else { stderr })
    }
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
