import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession, metadata, imageText, run, s, source} from '../bank-b6/fixture.mjs';
import {formatMedia} from '../../tools/m45/media.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';

const cases = [
  ['last in a loaded sub', 'sub jump { last OUT }', 'OUT: { print "a"; T::jump(); print "bad"; } print "z";', 'az'],
  ['next in a loaded sub', 'sub jump { next OUT }', 'OUT: for (1..2) { print $_; T::jump(); print "bad"; } print "z";', '12z'],
  ['redo in a loaded sub', 'sub jump { redo OUT }', 'my $n=0; OUT: { ++$n; T::jump() if $n<2; print $n; }', '2'],
  ['label in a loaded sub', 'sub run { INNER: { print "a"; T::jump(); print "bad"; } print "z"; } sub jump { last INNER }', 'T::run();', 'az'],
];
for (const [name, subs, body, expected] of cases) {
  test(name, async () => {
    const files = [['lib/T.pm', 'package T; ' + subs + ' 1;'], ['test.pl', body + ' 1;']];
    const program = 'use T (); require "./test.pl";';
    const perl = reference('m60-' + name, program, Object.fromEntries(files));
    assert.deepEqual(perl, {stdout:expected, stderr:'', status:0});
    const storageBytes = formatMedia(files.map(([name, code]) => ({name, bytes: Buffer.from(code)})));
    const a = await ExecutionSession.create(metadata, imageText, [source(program)],
      {storageBytes, maxTstates: 180000000});
    const r = run(a);
    assert.equal(r.stdout, expected);
    assert.equal(r.stderr, '');
    assert.equal(r.exitCode, 0);
    assert.deepEqual(checkBankOwnership(a.memory, s, {machineRoots:true}).problems, []);
  });
}

test('executed goto LABEL reports an unsupported operation', async () => {
  const code = 'goto DONE; print "before"; DONE: { print "after"; }';
  const session = await ExecutionSession.create(metadata, imageText, [source(code)]);
  const actual = run(session);
  assert.equal(actual.exitCode, 32);
  assert.equal(actual.stdout, '');
  assert.match(actual.stderr, /Z80 unsupported syntax at case.pl line 1/);
});
