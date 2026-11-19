import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession, imageText, metadata, source, run, s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';

const cases = [
  ['END', 'my $v=7; sub show {$v} END { print show() }'],
  ['two-END', 'my $v=7; sub bump {++$v} END {print bump()} END {print bump()}'],
  ['CHECK-INIT-END', 'my $v; BEGIN {$v=3} sub bump {++$v} CHECK {print bump()} INIT {print bump()} print bump(); END {print bump()}'],
  ['dynamic-replacement', 'sub output {"old"} END {print output()} *output=sub {"new"};'],
  ['module-END', 'use Shared (); print Shared::bump();', {'lib/Shared.pm': 'package Shared; my $v=4; sub bump {++$v} END {print bump()} 1;'}],
];
for (const [name, code, files = {}] of cases) {
  test('M59 phase calls existing named function ' + name, async () => {
    const perl = reference('m59-phase-named-' + name, code, files);
    assert.equal(perl.status, 0, perl.stderr);
    const inputs = [source(code), ...Object.entries(files).map(([name, text]) => ({...source(text, name), kind:'module'}))];
    const machine = await ExecutionSession.create(metadata, imageText, inputs, {maxTstates: 180000000});
    const result = run(machine);
    assert.equal(result.exitCode, perl.status, result.stderr);
    assert.equal(result.stdout, perl.stdout);
    assert.equal(result.stderr, perl.stderr);
    assert.deepEqual(checkBankOwnership(machine.memory, s, {machineRoots:true}).problems, []);
  });
}
