import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import {compareMediaFiles} from '../../tools/m53/compare-files.mjs';

test('compare final file names and contents in both directions', t => {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'z80perl-files-'));
  t.after(() => fs.rmSync(dir, {recursive: true, force: true}));
  fs.mkdirSync(path.join(dir, 'lib'));
  fs.writeFileSync(path.join(dir, 'driver.pl'), 'host driver');
  fs.writeFileSync(path.join(dir, 'lib/A.pm'), '1;');
  fs.writeFileSync(path.join(dir, 'result'), Buffer.from([0, 255]));
  const files = [{name: 'lib/A.pm', bytes: Buffer.from('1;')}, {name: 'result', bytes: Buffer.from([0, 255])}];
  assert(compareMediaFiles(dir, 'driver.pl', files).every(f => f.equal));
  assert.throws(() => compareMediaFiles(dir, 'driver.pl', [...files, files[1]]), /Duplicate file name/);
  const bad = [{name: 'result', bytes: Buffer.from([0, 254])}, {name: 'extra', bytes: Buffer.alloc(0)}];
  assert.deepEqual(compareMediaFiles(dir, 'driver.pl', bad).map(f => [f.name, f.reason]),
    [['extra', 'unexpected'], ['lib/A.pm', 'missing'], ['result', 'changed']]);
  fs.unlinkSync(path.join(dir, 'lib/A.pm'));
  assert(compareMediaFiles(dir, 'driver.pl', files.slice(1)).every(f => f.equal));
});
