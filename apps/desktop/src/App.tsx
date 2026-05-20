import { IDEShell } from '@/app/IDEShell'
import { WelcomeScreen } from '@/features/welcome/WelcomeScreen'
import { useProjectStore } from '@/stores/project-store'

export default function App() {
  const activeProjectPath = useProjectStore((s) => s.activeProjectPath)
  return activeProjectPath ? <IDEShell /> : <WelcomeScreen />
}
