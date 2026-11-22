import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {testMediaNotices} from '../../tools/m59/test-media-notices.mjs';

test('test media credits the actual Perl and CPAN sources and distinguishes user-supplied bytes', () => {
  const read = (name, path) => ({name, bytes: fs.readFileSync(path)});
  const files = [
    read('lib/Carp.pm', 'build/m0/reference/perl-5.44.0/lib/Carp.pm'),
    read('lib/Class/Accessor/Lite.pm', 'examples/m53/lib/Class/Accessor/Lite.pm'),
    {name: 'extra.pl', bytes: Buffer.from('1;')},
  ];
  const index = testMediaNotices(files)['test-media-sources.txt'];
  assert.match(index, /v5\.44\.0\/dist\/Carp\/lib\/Carp\.pm/);
  assert.match(index, /KAZUHO\/Class-Accessor-Lite-0\.08\/lib\/Class\/Accessor\/Lite\.pm/);
  assert.match(index, /extra\.pl  [a-f0-9]{64}\n追加の入力/);
});
