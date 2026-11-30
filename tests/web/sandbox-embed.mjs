// Run after npm run build:pages, with the z80emuweb Playwright dependencies installed.
import test from 'node:test';
import assert from 'node:assert/strict';
import {createServer} from 'node:http';
import {readFile} from 'node:fs/promises';
import {createRequire} from 'node:module';

const require = createRequire(new URL('../../z80emuweb/apps/web/package.json', import.meta.url));
const {chromium} = require('@playwright/test');
const pages = new URL('../../build/pages/', import.meta.url);
const types = {html:'text/html; charset=utf-8', js:'text/javascript', json:'application/json', css:'text/css', png:'image/png'};

test('slides and both consoles run inside a sandboxed article preview', async t => {
  const server = createServer(async (req, res) => {
    const {pathname, search} = new URL(req.url, 'http://localhost');
    if (pathname === '/reader' || pathname === '/article') {
      res.setHeader('Content-Type', types.html);
      const view = new URLSearchParams(search).get('view');
      const src = {slides:'/app/yapcjapan2026-slide/', stage:'/app/?stage', console:'/app/'}[view];
      if (!src) return res.writeHead(404).end();
      if (pathname === '/reader') {
        res.end(`<iframe sandbox="allow-scripts" src="/article?view=${view}" width="980" height="650"></iframe>`);
      } else {
        res.setHeader('Content-Security-Policy', "sandbox allow-scripts; form-action 'none'");
        res.end(`<iframe src="${src}" width="900" height="580"></iframe>`);
      }
      return;
    }
    if (!pathname.startsWith('/app/')) return res.writeHead(404).end();
    const name = pathname.slice(5) + (pathname.endsWith('/') ? 'index.html' : '');
    try {
      const bytes = await readFile(new URL('./' + name, pages));
      res.writeHead(200, {'Access-Control-Allow-Origin':'*', 'Content-Type':types[name.split('.').pop()]});
      res.end(bytes);
    } catch {
      res.writeHead(404).end();
    }
  });
  await new Promise(resolve => server.listen(0, '127.0.0.1', resolve));
  t.after(() => new Promise(resolve => server.close(resolve)));
  const browser = await chromium.launch({channel:process.env.CHROME_CHANNEL || undefined});
  try {
    const page = await browser.newPage();
    page.setDefaultTimeout(60000);
    const base = 'http://127.0.0.1:' + server.address().port;
    for (const view of ['slides','stage','console']) {
      await page.goto(base + '/reader?view=' + view);
      const app = page.frameLocator('iframe').frameLocator('iframe');
      assert.equal(await app.locator('body').evaluate(el => el.ownerDocument.defaultView.origin), 'null');
      if (view === 'slides') {
        await app.locator('#next:enabled').press('Enter');
        await app.locator('[data-scene="origin"]').waitFor();
      } else if (view === 'stage') {
        await app.locator('#advance:enabled').press('Enter');
        await app.locator('#step:enabled').waitFor();
        await app.locator('#advance').press('Enter');
        await app.locator('#stdout').filter({hasText:'hello, YAPC!'}).waitFor();
      } else {
        await app.locator('#run:enabled').press('Enter');
        await app.locator('#stdout').filter({hasText:'hello Z80'}).waitFor();
      }
    }
  } finally {
    await browser.close();
  }
});
