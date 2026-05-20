import { useUIStore } from '@/stores/ui-store'
import { ProjectPanel } from '@/features/project/ProjectPanel'
import { ComponentLibraryPanel } from '@/features/component-library/ComponentLibraryPanel'

function PlaceholderPanel({ label }: { label: string }) {
  return <div className="p-3 text-xs text-nx-muted">{label}</div>
}

function PanelContent({ activity }: { activity: string }) {
  switch (activity) {
    case 'project':    return <ProjectPanel />
    case 'components': return <ComponentLibraryPanel />
    case 'hardware':   return <PlaceholderPanel label="Hardware Graph Explorer" />
    case 'firmware':   return <PlaceholderPanel label="Firmware Bindings" />
    case 'runtime':    return <PlaceholderPanel label="Runtime Controls" />
    case 'network':    return <PlaceholderPanel label="Network Topology" />
    case 'problems':   return <PlaceholderPanel label="Problems" />
    case 'plugins':    return <PlaceholderPanel label="Installed Plugins" />
    case 'mcp':        return <PlaceholderPanel label="MCP / AI Agent" />
    case 'settings':   return <PlaceholderPanel label="Settings" />
    default:           return <PlaceholderPanel label={activity} />
  }
}

export function LeftPanel() {
  const { leftPanelOpen, activeActivity } = useUIStore()

  if (!leftPanelOpen) return null

  return (
    <div className="w-[260px] shrink-0 flex flex-col bg-nx-panel border-r border-nx-border overflow-hidden">
      <PanelContent activity={activeActivity} />
    </div>
  )
}
