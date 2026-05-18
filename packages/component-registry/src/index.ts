/**
 * NexusSim Component Registry
 *
 * Manages hardware component definitions.
 * Component definitions are loaded from JSON files in ../components/
 */

import type { ComponentDefinition } from '@nexussim/schema';

export interface ComponentRegistry {
  components: Map<string, ComponentDefinition>;
  getComponent(id: string): ComponentDefinition | undefined;
  listComponents(): ComponentDefinition[];
  listByCategory(category: string): ComponentDefinition[];
}

/**
 * Create an empty registry.
 *
 * In the future, this would load component definitions from files.
 * For now, it returns a placeholder registry.
 */
export function createRegistry(): ComponentRegistry {
  return {
    components: new Map(),
    getComponent(id: string) {
      return this.components.get(id);
    },
    listComponents() {
      return Array.from(this.components.values());
    },
    listByCategory(category: string) {
      return Array.from(this.components.values()).filter(
        (c) => c.category === category || c.category.startsWith(category + '/')
      );
    },
  };
}

/**
 * Register a component definition in the registry.
 */
export function registerComponent(
  registry: ComponentRegistry,
  component: ComponentDefinition
): void {
  if (registry.components.has(component.id)) {
    console.warn(`Component ${component.id} already registered, overwriting`);
  }
  registry.components.set(component.id, component);
}
