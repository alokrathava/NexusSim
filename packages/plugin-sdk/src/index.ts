/**
 * NexusSim Plugin SDK (Placeholder)
 *
 * This is a placeholder for the future plugin system.
 * Do not implement plugin runtime yet.
 */

export type PluginType = 'toolchain' | 'validator' | 'component-provider' | 'simulator';
export type PluginPermission = 'read-project' | 'write-project' | 'run-processes' | 'network-access';

export interface PluginManifest {
  id: string;
  name: string;
  version: string;
  description?: string;
  author?: string;
  type: PluginType;
  permissions?: PluginPermission[];
  main?: string;
}

/**
 * TODO(nexussim-mvp): Implement plugin system after core engines are stable.
 *
 * Plugin system should:
 * - Load plugins from ~/.nexussim/plugins/
 * - Validate plugin manifests
 * - Sandbox plugin execution
 * - Manage plugin permissions
 * - Provide plugin APIs for:
 *   - Adding validation rules
 *   - Adding components
 *   - Adding toolchains
 *   - Extending simulator
 */
