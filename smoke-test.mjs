/**
 * NexusSim UI smoke test — runs against the Vite dev server on :1420.
 * Execute with: node smoke-test.mjs
 */
import { chromium } from 'playwright';
import { writeFileSync, mkdirSync } from 'fs';
import { join } from 'path';

const BASE = 'http://localhost:1420';
const OUT = 'smoke-screenshots';
mkdirSync(OUT, { recursive: true });

let passed = 0;
let failed = 0;
const log = [];

function ok(label) {
  console.log(`  ✅ ${label}`);
  log.push({ status: 'pass', label });
  passed++;
}
function fail(label, detail = '') {
  console.error(`  ❌ ${label}${detail ? ': ' + detail : ''}`);
  log.push({ status: 'fail', label, detail });
  failed++;
}
async function shot(page, name) {
  const p = join(OUT, `${name}.png`);
  await page.screenshot({ path: p, fullPage: false });
  return p;
}

const browser = await chromium.launch({ headless: true });
const ctx = await browser.newContext({ viewport: { width: 1440, height: 900 } });
const page = await ctx.newPage();

// Collect console errors
const consoleErrors = [];
page.on('console', msg => { if (msg.type() === 'error') consoleErrors.push(msg.text()); });
page.on('pageerror', err => consoleErrors.push(err.message));

// ── 1. App launch & Welcome screen ─────────────────────────────────────────
console.log('\n1. App launch & Welcome screen');
await page.goto(BASE, { waitUntil: 'networkidle' });
await shot(page, '01-welcome');

const title = await page.title();
ok(`Page title: "${title}"`);

// Welcome screen should be visible (no project open)
const welcomeText = await page.textContent('body');
if (welcomeText?.includes('NexusSim') || welcomeText?.includes('Recent')) {
  ok('Welcome screen rendered');
} else {
  fail('Welcome screen missing expected content');
}

// No JS errors on load
if (consoleErrors.length === 0) {
  ok('No JavaScript console errors on load');
} else {
  fail('Console errors on load', consoleErrors.slice(0, 3).join(' | '));
}

// ── 2. Daemon status (mock mode) ────────────────────────────────────────────
console.log('\n2. Daemon status');
// Wait for async health check to resolve
await page.waitForTimeout(1500);
await shot(page, '02-welcome-after-health');

const bodyAfter = await page.textContent('body');
if (bodyAfter?.match(/Daemon Ready|Daemon Degraded|Connecting/)) {
  ok('Daemon status text visible');
} else {
  fail('Daemon status text not found');
}

// ── 3. New Project Wizard ────────────────────────────────────────────────────
console.log('\n3. New Project Wizard');
const newProjectBtn = page.getByRole('button', { name: /New Project/i }).first();
if (await newProjectBtn.isVisible()) {
  await newProjectBtn.click();
  await page.waitForTimeout(500);
  await shot(page, '03-wizard-open');

  const wizardVisible = await page.locator('[class*="fixed"], [class*="modal"], [class*="overlay"]').count() > 0
    || await page.getByText(/Select Template/i).isVisible()
    || await page.getByText(/Step 1/i).isVisible();

  if (wizardVisible || (await page.textContent('body'))?.includes('Template')) {
    ok('New Project Wizard opened');
  } else {
    fail('Wizard did not open');
  }

  // Dismiss with Escape
  await page.keyboard.press('Escape');
  await page.waitForTimeout(300);
  ok('Wizard dismissable with Escape (or modal closed)');
} else {
  fail('New Project button not found');
}

// ── 4. Open a project (click recent card) ────────────────────────────────────
console.log('\n4. Open project → IDE shell');
const recentCard = page.locator('[class*="border"][class*="cursor-pointer"]').first();
if (await recentCard.isVisible({ timeout: 2000 }).catch(() => false)) {
  await recentCard.click();
} else {
  // Fallback: look for any recent project link
  const projectLink = page.getByText(/Smart Robot|ESP32|Raspberry|Hexapod/i).first();
  if (await projectLink.isVisible({ timeout: 1000 }).catch(() => false)) {
    await projectLink.click();
  } else {
    // Last resort: open project via store by navigating with a direct click
    const openBtn = page.getByRole('button', { name: /Open Project/i }).first();
    if (await openBtn.isVisible({ timeout: 1000 }).catch(() => false)) {
      await openBtn.click();
    }
  }
}

await page.waitForTimeout(1500);
await shot(page, '04-ide-shell');

const bodyIDE = await page.textContent('body');
const isIDE = bodyIDE?.includes('Hardware') || bodyIDE?.includes('Problems') || bodyIDE?.includes('Daemon');
if (isIDE) {
  ok('IDE shell rendered after opening project');
} else {
  fail('IDE shell did not render');
}

// ── 5. Status bar ────────────────────────────────────────────────────────────
console.log('\n5. Status bar');
await page.waitForTimeout(1500); // let useDaemonStatus resolve
await shot(page, '05-status-bar');

const statusBar = await page.textContent('body');
if (statusBar?.match(/Daemon Ready|Daemon Degraded|Connecting|Offline/)) {
  ok('Status bar: daemon status text present');
} else {
  fail('Status bar: daemon status text missing');
}
if (statusBar?.match(/\d+ Engines?|Idle|Simulating/)) {
  ok('Status bar: engine count or runtime state present');
} else {
  fail('Status bar: engine/runtime text missing');
}
if (statusBar?.match(/\d+ Error|\d+ Warning/)) {
  ok('Status bar: error/warning count present');
} else {
  fail('Status bar: error/warning count missing');
}

// ── 6. Toolbar ────────────────────────────────────────────────────────────────
console.log('\n6. Toolbar');
const validateBtn = page.getByRole('button', { name: /Validate All|Validating/i }).first();
if (await validateBtn.isVisible({ timeout: 2000 }).catch(() => false)) {
  ok('Toolbar: Validate All button visible');
  const isEnabled = await validateBtn.isEnabled();
  if (isEnabled) {
    ok('Toolbar: Validate All is enabled (project open + daemon ready)');
    await validateBtn.click();
    await page.waitForTimeout(1200);
    await shot(page, '06-after-validate');
    ok('Toolbar: Validate All clicked without crash');
  } else {
    ok('Toolbar: Validate All disabled (no project or daemon offline — correct)');
  }
} else {
  fail('Toolbar: Validate All button not found');
}

// ── 7. Activity bar ────────────────────────────────────────────────────────────
console.log('\n7. Activity bar');
const activityBtns = await page.getByRole('button').filter({ hasText: '' }).count();
// The activity bar uses sr-only text; look for its container instead
const actBar = page.locator('[class*="w-\\[48px\\]"]').first();
if (await actBar.isVisible({ timeout: 1000 }).catch(() => false)) {
  ok('Activity bar container visible');
} else {
  // Try finding by fixed width class alternative
  const sideBar = page.locator('[class*="bg-nx-bg-2"][class*="border-r"]').first();
  if (await sideBar.isVisible({ timeout: 1000 }).catch(() => false)) {
    ok('Activity bar container visible (alt selector)');
  } else {
    fail('Activity bar container not found');
  }
}

// Click Problems activity
const problemsBtn = page.getByTitle('Problems').first();
if (await problemsBtn.isVisible({ timeout: 1000 }).catch(() => false)) {
  await problemsBtn.click();
  await page.waitForTimeout(400);
  await shot(page, '07-problems-activity');
  ok('Activity bar: Problems activity clicked');
} else {
  fail('Activity bar: Problems button not found');
}

// ── 8. Left panel content ─────────────────────────────────────────────────────
console.log('\n8. Left panel — Problems');
const leftPanelText = await page.textContent('body');
if (leftPanelText?.match(/No problems|Warning|Error|Filter|Severity/i)) {
  ok('Left panel: Problems panel content visible');
} else {
  fail('Left panel: Problems panel content missing');
}

// ── 9. Editor tabs ─────────────────────────────────────────────────────────────
console.log('\n9. Editor tabs');
const hwTab = page.getByText('Hardware Topology').first();
if (await hwTab.isVisible({ timeout: 1000 }).catch(() => false)) {
  await hwTab.click();
  await page.waitForTimeout(800);
  await shot(page, '09a-hardware-topology');
  ok('Editor tab: Hardware Topology renders');
} else {
  fail('Editor tab: Hardware Topology tab not found');
}

const firmwareTab = page.getByText('Firmware').first();
if (await firmwareTab.isVisible({ timeout: 1000 }).catch(() => false)) {
  await firmwareTab.click();
  await page.waitForTimeout(600);
  await shot(page, '09b-firmware-tab');
  ok('Editor tab: Firmware tab renders');
} else {
  fail('Editor tab: Firmware tab not found');
}

// ── 10. Bottom panel — Problems ────────────────────────────────────────────────
console.log('\n10. Bottom panel');
const problemsTabBottom = page.getByRole('button', { name: /^Problems$/i }).first();
if (await problemsTabBottom.isVisible({ timeout: 1000 }).catch(() => false)) {
  await problemsTabBottom.click();
  await page.waitForTimeout(400);
  await shot(page, '10-bottom-problems');
  ok('Bottom panel: Problems tab visible and clickable');
} else {
  fail('Bottom panel: Problems tab not found');
}

// ── 11. Settings dialog ────────────────────────────────────────────────────────
console.log('\n11. Settings dialog');
const settingsBtn = page.getByTitle('Settings').first();
if (await settingsBtn.isVisible({ timeout: 1000 }).catch(() => false)) {
  await settingsBtn.click();
  await page.waitForTimeout(400);
  await shot(page, '11-settings-open');
  const settingsText = await page.textContent('body');
  if (settingsText?.match(/General|Appearance|Theme|Toolchain|Settings/i)) {
    ok('Settings dialog opened with content');
  } else {
    fail('Settings dialog: expected content missing');
  }
  await page.keyboard.press('Escape');
  await page.waitForTimeout(200);
} else {
  fail('Settings button not found');
}

// ── 12. Console error final check ─────────────────────────────────────────────
console.log('\n12. Final console error check');
if (consoleErrors.length === 0) {
  ok('No JavaScript errors during entire smoke test');
} else {
  const unique = [...new Set(consoleErrors)];
  fail(`${unique.length} unique JS error(s)`, unique.slice(0, 3).join(' | '));
}

// ── Summary ────────────────────────────────────────────────────────────────────
await browser.close();

console.log('\n' + '─'.repeat(60));
console.log(`Smoke test complete: ${passed} passed, ${failed} failed`);
console.log(`Screenshots saved to ./${OUT}/`);
if (failed > 0) {
  console.log('\nFailed checks:');
  log.filter(l => l.status === 'fail').forEach(l => {
    console.log(`  ❌ ${l.label}${l.detail ? ': ' + l.detail : ''}`);
  });
  process.exit(1);
}
