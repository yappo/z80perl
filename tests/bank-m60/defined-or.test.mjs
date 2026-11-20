import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession, imageText, metadata, run, source} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';

const cases = {
  undef: 'print undef // 7, ":", undef() // 8;',
  sideEffect: 'my $n=0; my $v=undef // ++$n; print $v, ":", $n;',
  pos: '$_="ab"; print pos // 7; /a/g; print CORE::pos // 7;',
  core: 'print defined(CORE::undef // 7);',
  array: 'sub f { my $v=shift // 7; return $v, pop // 9 } print join(":", f(0,"")), ";", join(":", f());',
  readline: 'print readline // "empty";',
  assignment: 'my $x; $x //= 7; $x //= 8; print $x/2;',
  emptyPattern: '$_="ab"; /a/; print // ? "match" : "miss";',
  regexDefault: '$_="ab"; print undef // /b/;',
};

for (const [name, code] of Object.entries(cases)) {
  test('defined-or and slash parsing: '+name, async () => {
    const perl = reference('review-dor-'+name, code);
    assert.equal(perl.status, 0, perl.stderr);
    const session = await ExecutionSession.create(metadata, imageText, [source(code)]);
    const actual = run(session);
    assert.equal(actual.exitCode, 0, actual.stderr);
    assert.equal(actual.stdout, perl.stdout);
    assert.equal(actual.stderr, perl.stderr);
  });
}
