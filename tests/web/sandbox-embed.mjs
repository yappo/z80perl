// Run after npm run build:pages, with the z80emuweb Playwright dependencies installed.
import test from 'node:test';
import assert from 'node:assert/strict';
import {createServer} from 'node:http';
import {readFile} from 'node:fs/promises';
import {createRequire} from 'node:module';
import {slideFrame} from '../../web/embed-frame.mjs';

const require = createRequire(new URL('../../z80emuweb/apps/web/package.json', import.meta.url));
const {chromium,expect} = require('@playwright/test');
const pages = new URL('../../build/pages/', import.meta.url);
const types = {html:'text/html; charset=utf-8', js:'text/javascript', json:'application/json', css:'text/css', png:'image/png'};

async function checkSlideLayout(page, wrapper) {
  const deck = wrapper.frameLocator('iframe');
  await deck.locator('.title-slide h1').waitFor();
  const frame = wrapper.locator('iframe');
  for (const width of [1000,640,375]) {
    await page.setViewportSize({width,height:840});
    const drawnWidth = Math.min(width,800);
    await expect.poll(async () => Math.round((await frame.boundingBox()).width)).toBe(drawnWidth);
    const bounds = await frame.boundingBox();
    const outer = await wrapper.owner().boundingBox();
    assert(Math.abs(bounds.x - outer.x) <= 1 && Math.abs(bounds.y - outer.y) <= 1);
    assert(Math.abs(bounds.height - drawnWidth * 9 / 16) <= 1);
    const geometry = await deck.locator('main').evaluate(main => {
      const rect = selector => main.querySelector(selector).getBoundingClientRect().toJSON();
      const heading = main.ownerDocument.createRange();
      heading.selectNodeContents(main.querySelector('.title-slide h1'));
      return {title:heading.getBoundingClientRect().toJSON(), monitor:rect('.monitor-pane'), nav:rect('footer nav'),
        width:main.ownerDocument.defaultView.innerWidth, height:main.ownerDocument.defaultView.innerHeight};
    });
    assert(geometry.title.right <= geometry.monitor.left, 'CPU monitor to the right of the full title');
    for (const box of [geometry.title,geometry.monitor,geometry.nav]) {
      assert(box.left >= 0 && box.top >= 0 && box.right <= geometry.width + 1 && box.bottom <= geometry.height + 1);
    }
    assert.equal(geometry.width,1280);
    assert.equal(geometry.height,720);
  }
  await deck.locator('#next:enabled').click();
  await deck.locator('[data-scene="origin"]').waitFor();
  await expect.poll(() => wrapper.locator('html').evaluate(el => el.ownerDocument.location.hash)).toBe('#2');
  await page.evaluate(() => history.back());
  await deck.locator('.title-slide h1').waitFor();
  await page.evaluate(() => history.forward());
  await deck.locator('[data-scene="origin"]').waitFor();
  await deck.locator('#page-number').selectOption('29');
  const demo = deck.locator('[data-scene="hello"]');
  await demo.locator('textarea').fill('print "embedded slide works";');
  await demo.locator('button.demo-run').click();
  await demo.locator('.guest-output').filter({hasText:'embedded slide works'}).waitFor();
}

test('slides and both consoles run inside a sandboxed article preview', async t => {
  const server = createServer(async (req, res) => {
    const {pathname, search} = new URL(req.url, 'http://localhost');
    if (pathname === '/reader' || pathname === '/article') {
      res.setHeader('Content-Type', types.html);
      const view = new URLSearchParams(search).get('view');
      const site = process.env.Z80PERL_TEST_SITE || '/app/';
      const src = {slides:site+'yapcjapan2026-slide/', stage:site+'?stage', console:site}[view];
      if (!src) return res.writeHead(404).end();
      if (pathname === '/reader') {
        res.end(`<!doctype html><body style="margin:0"><iframe sandbox="allow-scripts" src="/article?view=${view}" style="width:100%;height:760px;border:0"></iframe>`);
      } else {
        res.setHeader('Content-Security-Policy', "sandbox allow-scripts; form-action 'none'");
        const frame = view === 'slides' ? slideFrame(src,'YAPC::Tokyo 2026') : `<iframe src="${src}" width="900" height="580"></iframe>`;
        res.end('<!doctype html><body style="margin:0">' + frame);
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
        await checkSlideLayout(page,app);
        await page.setViewportSize({width:1280,height:720});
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
    const phone = await browser.newPage({viewport:{width:390,height:844},isMobile:true,hasTouch:true});
    await phone.goto((process.env.Z80PERL_TEST_SITE || base+'/app/')+'yapcjapan2026-slide/');
    await phone.locator('.title-slide h1').waitFor();
    const screen = await phone.locator('.screen').boundingBox();
    const monitor = await phone.locator('.monitor-pane').boundingBox();
    assert(monitor.y >= screen.y + screen.height - 1, 'direct mobile view stacks the monitor below the slide');
    await phone.locator('#next:enabled').tap();
    await phone.locator('[data-scene="origin"]').waitFor();
  } finally {
    await browser.close();
  }
});
