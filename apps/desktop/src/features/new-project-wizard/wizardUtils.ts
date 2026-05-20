const PACKAGE_ID_RE = /^[a-z][a-z0-9_]*(\.[a-z][a-z0-9_]*)+$/

export function validatePackageId(id: string): boolean {
  return PACKAGE_ID_RE.test(id)
}

export function suggestPackageId(projectName: string): string {
  const segment = projectName
    .toLowerCase()
    .replace(/[^a-z0-9]/g, '')
    .replace(/^[0-9]+/, '')
  return segment ? `io.revax.${segment}` : 'io.revax.myproject'
}

export function toFolderName(name: string): string {
  return name.trim().replace(/\s+/g, '_').replace(/[^a-zA-Z0-9_-]/g, '') || 'MyProject'
}

export function computeProjectPath(location: string, name: string): string {
  const folder = toFolderName(name)
  const base = location.replace(/[/\\]+$/, '')
  const sep = base.includes('\\') ? '\\' : '/'
  return `${base}${sep}${folder}`
}
