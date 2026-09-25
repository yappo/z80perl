// Start the z80emuweb Vite server first (see report.md). No source changes.
import { createRequire } from 'node:module';
import { mkdir, writeFile } from 'node:fs/promises';
import { fileURLToPath } from 'node:url';
import path from 'node:path';
const root = fileURLToPath(new URL('../../../', import.meta.url));
const require = createRequire(path.join(root, 'z80emuweb/package.json'));
const { chromium } = require('@playwright/test');
const browser = await chromium.launch({ headless: true });
try {
  const page = await browser.newPage();
  const errors = [];
  page.on('pageerror', e => errors.push(e.message));
  await page.goto(process.argv[2] ?? 'http://127.0.0.1:4173/');
  await page.waitForFunction(() => document.querySelector('#boot-status')?.textContent?.includes('READY'));
  await page.getByRole('tab', { name: 'ASSEMBLER', exact: true }).click();
  await page.locator('#asm-editor').fill('ORG 0x0200\nTHIS_IS_NOT_AN_OPCODE');
  await page.locator('#asm-run').click();
  await page.waitForFunction(() => document.querySelector('#asm-run-status')?.textContent?.includes('Assemble failed'));
  // Allow animation-frame cleanup to run before checking whether the UI recovers.
  await page.evaluate(() => new Promise(resolve => requestAnimationFrame(() => requestAnimationFrame(resolve))));
  const afterError = {
    status: await page.locator('#asm-run-status').textContent(),
    runDisabled: await page.locator('#asm-run').isDisabled(),
    assembleDisabled: await page.locator('#asm-assemble').isDisabled(),
  };
  await page.locator('#asm-editor').fill('ORG 0x0200\nHALT');
  const afterCorrection = {
    runDisabled: await page.locator('#asm-run').isDisabled(),
    assembleDisabled: await page.locator('#asm-assemble').isDisabled(),
  };
  await page.locator('#asm-stop').click();
  const afterStop = { runDisabled: await page.locator('#asm-run').isDisabled() };
  const result = { id: 'WEB-01-error-recovery', browser: browser.version(),
    expected: { runDisabledAfterError: false, assembleDisabledAfterError: false },
    actual: { afterError, afterCorrection, afterStop }, pageErrors: errors };
  const output = path.join(root, 'build/z80emuweb-audit-2026-09-25');
  await mkdir(output, { recursive: true });
  await page.screenshot({ path: path.join(output, 'web-after-stop.png') });
  await writeFile(path.join(output, 'web-observations.json'), `${JSON.stringify(result, null, 2)}\n`);
  console.log(JSON.stringify(result, null, 2));
} finally { await browser.close(); }
