import http from 'node:http';
import fs from 'node:fs/promises';
import path from 'node:path';
const root = path.resolve('build/web');
const port = Number(process.env.PORT || 8080);
const mime = { '.html': 'text/html; charset=utf-8', '.css': 'text/css; charset=utf-8',
  '.js': 'text/javascript; charset=utf-8', '.json': 'application/json; charset=utf-8',
  '.inc': 'text/plain; charset=utf-8', '.mjs': 'text/plain; charset=utf-8',
  '.bin': 'application/octet-stream', '.png': 'image/png', '.xml': 'text/xml; charset=utf-8', '.map': 'application/json; charset=utf-8' };
// Serve only browser assets, never repository files or source submitted in the UI.
const allowed = new Set(['index.html', 'styles.css', 'app.js', 'app.js.map', 'licenses.html', 'licenses/sort-perl.inc', 'licenses/generate-perl-sort.mjs', 'worker.js', 'worker.js.map', 'runtime.json', 'image.json']);
for (const file of ['projection.html','yapcjapan2026-slide/index.html','yapcjapan2026-slide/oembed.json','yapcjapan2026-slide/oembed.xml','deck.css','projection.js','projection-app.js','projection-worker.js','classic.js','yapc-tokyo-2026-card.png','z80perl-console-card.png']) {
  allowed.add(file);
  if (file.endsWith('.js')) allowed.add(file+'.map');
}
const server = http.createServer(async (req, res) => {
  res.setHeader('Cache-Control', 'no-store');
  res.setHeader('X-Content-Type-Options', 'nosniff');
  res.setHeader('Content-Security-Policy', "default-src 'self'; script-src 'self'; worker-src 'self'; style-src 'self'; connect-src 'self'; object-src 'none'; base-uri 'none'; frame-ancestors 'none'");
  try {
    if (!['GET', 'HEAD'].includes(req.method)) { res.writeHead(405); res.end(); return; }
    const url = new URL(req.url, 'http://localhost');
    const projection = url.searchParams.has('deck');
    let name = url.pathname === '/' ? (projection ? 'projection.html' : 'index.html') : url.pathname.slice(1);
    if (name === 'yapcjapan2026-slide/') name += 'index.html';
    if (!allowed.has(name)) { res.writeHead(404); res.end('Not found'); return; }
    const bytes = await fs.readFile(path.join(root, name));
    res.setHeader('Content-Type', mime[path.extname(name)]);
    res.writeHead(200); res.end(req.method === 'HEAD' ? undefined : bytes);
  } catch { res.writeHead(500); res.end('Build the console with npm run build:web'); }
});
server.on('error', error => { console.error(error.message); process.exitCode = 1; });
server.listen(port, '127.0.0.1', () => console.log(`Z80 Perl console: http://127.0.0.1:${server.address().port}`));
