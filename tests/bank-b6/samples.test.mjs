import test from 'node:test';
import assert from 'node:assert/strict';
import {loadSample} from '../../web/samples.mjs';
import fs from 'node:fs';

test('each sample supplies its complete set of inputs', () => {
  const metadata = JSON.parse(fs.readFileSync('build/web/runtime.json'));
  const text = {hello: 'print "hello Z80\\n";'};
  const load = name => loadSample(name, metadata, text);
  const modules = load('modules');
  assert.deepEqual(modules.sources.map(f=>[f.name,f.kind]),
    [['modules.pl','run'], ['lib/Counter.pm','module'], ['lib/Answers.pm','module']]);
  const records = load('records');
  assert(records.stdinBytes.length && records.storageBytes.length);
  const hello = load('hello');
  assert.deepEqual(hello.sources, [{name:'case.pl', kind:'run', bytes:new TextEncoder().encode(text.hello)}]);
  assert.equal(hello.stdinBytes.length, 0);
  assert.equal(hello.storageBytes.length, 0);
  assert.equal(hello.minRamPages, 0);
  assert.equal(hello.minTstates, 0);
  const config = load('configModules');
  assert.equal(config.minRamPages, 512);
  assert.equal(config.minTstates, 5_000_000_000);
  assert.equal(load('files').stdinBytes.length, 0);
  records.stdinBytes.fill(0);
  assert.notDeepEqual(load('records').stdinBytes, records.stdinBytes);
});
