import { openUrl as tauriOpenUrl } from '@tauri-apps/plugin-opener'

/**
 * Open a URL in the system default browser.
 * Uses tauri-plugin-opener when running inside Tauri; falls back to
 * window.open() in plain browser dev mode.
 */
export async function openUrl(url: string): Promise<void> {
  if (typeof window !== 'undefined' && window.__TAURI_INTERNALS__) {
    await tauriOpenUrl(url)
  } else {
    window.open(url, '_blank', 'noreferrer')
  }
}
