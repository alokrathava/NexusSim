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
        ])
        .run(tauri::generate_context!())
        .expect("error while running tauri application");
}
