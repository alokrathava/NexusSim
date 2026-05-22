// Prevents a console window from appearing on Windows in release builds.
#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]

mod commands;

fn main() {
    tauri::Builder::default()
        .plugin(tauri_plugin_opener::init())
        .invoke_handler(tauri::generate_handler![
            commands::invoke_daemon,
            commands::pick_folder,
            commands::detect_toolchains,
            commands::read_project_file,
            commands::read_project_tree,
            commands::git_status,
            commands::git_log,
            commands::git_stage,
            commands::git_unstage,
            commands::git_stage_all,
            commands::git_unstage_all,
            commands::git_commit,
        ])
        .run(tauri::generate_context!())
        .expect("error while running tauri application");
}
