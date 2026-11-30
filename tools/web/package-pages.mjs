import {copyFileSync, mkdirSync, mkdtempSync, renameSync, rmSync, writeFileSync} from 'node:fs';
import {dirname, join} from 'node:path';

// build/web can also contain local test output. Publish only the browser assets.
const files = [
  'index.html', 'styles.css', 'app.js', 'worker.js', 'image.json', 'runtime.json',
  'yapcjapan2026-slide/index.html', 'projection.html', 'deck.css', 'projection.js', 'projection-app.js',
  'yapcjapan2026-slide/oembed.json', 'yapcjapan2026-slide/oembed.xml',
  'projection-worker.js', 'classic.js', 'licenses.html',
  'yapc-tokyo-2026-card.png', 'z80perl-console-card.png',
  'licenses/sort-perl.inc', 'licenses/generate-perl-sort.mjs',
];
const stage = mkdtempSync('build/pages-');
try {
  for (const file of files) {
    const dest = join(stage, file);
    mkdirSync(dirname(dest), {recursive:true});
    copyFileSync(join('build/web', file), dest);
  }
  writeFileSync(join(stage, '.nojekyll'), '');
  rmSync('build/pages', {recursive:true, force:true});
  renameSync(stage, 'build/pages');
} finally {
  rmSync(stage, {recursive:true, force:true});
}
