import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {createHash} from 'node:crypto';
import {inspectMedia} from '../../tools/m45/media.mjs';
import {ExecutionSession} from '../../build/web/session.mjs';

const read = name => fs.readFileSync(name, 'utf8');
const web = JSON.parse(read('build/web/runtime.json'));
const originals = {
  'lib/strict.pm': '0872f18b118ef3a8b4a77449d43c16b98e6dbfd0c58b5ea310736d91b557d62e',
  'lib/warnings.pm': '732b1dfd9140f79d5a98f48f67beb70db5457bd7ab2612b114181e98f7af3d25',
  'lib/utf8.pm': '21e36d52a4fae2c70ec1686b82b8366389edc81f8ef5019af24c036e28fd1031',
  'lib/Class/Accessor/Lite.pm': '75483b63aa55ff6ee416106b7a9c5147c636e07b0d2b846fd7eec11d862342c1',
  'lib/Config/Tiny.pm': 'd4d9293855a91b436198b1f6dacd26d73d5e6d6f2c342ca21bf4ab6488d37496',
};
const hash = bytes => createHash('sha256').update(bytes).digest('hex');

test('the console retains the pinned modules and includes the license files in exported media', () => {
  for (const sample of [web.strictExample, web.warningsExample, web.unicodeExample]) {
    const file = sample.find(source => source.kind === 'module');
    assert.equal(hash(file.text), originals[file.name], file.name);
  }
  const files = new Map(inspectMedia(Buffer.from(web.configExample.storage, 'base64')).files.map(f => [f.name, f.bytes]));
  for (const [name, digest] of Object.entries(originals).filter(([k]) => k !== 'lib/warnings.pm')) assert.equal(hash(files.get(name)), digest, name);
  for (const name of ['module-sources.txt', 'Artistic.txt', 'Perl-README.txt', 'Config-Tiny-LICENSE.txt', 'z80perl-LICENSE.txt', 'Copying']) {
    assert.equal(Buffer.from(files.get('licenses/' + name)).toString(), web.notices[name], name);
  }
});

test('the ROM, console notice page and standalone snapshot carry the corresponding sources and terms', async () => {
  const licensePage = read('build/web/licenses.html');
  assert.match(read('build/web/index.html'), /href="licenses\.html"/);
  for (const [name, source] of Object.entries({
    'sort-perl.inc': 'runtime/bank/sort-perl.inc',
    'generate-perl-sort.mjs': 'tools/bank/generate-perl-sort.mjs',
    'Unicode-3.0.txt': 'licenses/Unicode-3.0.txt',
    'Artistic.txt': 'examples/m40/Artistic', 'Copying': 'licenses/Copying',
    'Config-Tiny-LICENSE.txt': 'examples/m53/Config-Tiny-LICENSE', 'z80perl-LICENSE.txt': 'LICENSE',
  })) {
    const original = fs.readFileSync(source);
    assert.deepEqual(fs.readFileSync('build/bank/runtime/licenses/' + name), original);
    assert.equal(web.notices[name], original.toString());
    assert(licensePage.includes(name), name);
  }
  const image = read('build/web/image.json');
  const session = await ExecutionSession.create(web, image, [{name: 'a.pl', bytes: Buffer.from('1;')}]);
  session.start('boundary');
  while (session.status === 'running') session.advance();
  const saved = await session.save();
  assert.deepEqual(JSON.parse(JSON.parse(saved).data).notices, web.notices);
  const resumed = await ExecutionSession.restore(web, image, saved);
  resumed.start();
  while (resumed.status === 'running') resumed.advance();
  assert.equal(resumed.observe().exitCode, 0);
});
