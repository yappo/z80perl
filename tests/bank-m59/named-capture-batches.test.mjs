import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession, imageText, metadata, source, run, s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';

const moduleCode = 'package Boundary; sub import {} 1;';
const cases = [
  ['scalar-write', 'my $v=4;sub first{$v} use Boundary;sub second{++$v}print first(),second(),first();'],
  ['hash-object', 'my $v={};sub store{$v->{k}=$_[0]}use Boundary;sub fetch{$v->{k}}my $x={};store($x);print fetch()==$x?1:0;'],
  ['array', 'my @v=(3);sub first{@v}use Boundary;sub second{push @v,4}second();print first();'],
  ['across-BEGIN', 'my $v;sub first{$v}BEGIN{1}sub second{$v} $v=8;print first(),second();'],
  ['nested-use', 'my $v=7;sub first{$v}sub between{use Boundary;1}sub last_value{$v}print first(),last_value();'],
  ['caller-pad', 'my $x={k=>1};sub first{$x} use Boundary;sub again{$x}my $a=first();my $b=again();print $a==$b?1:0;'],
  ['inner-parent', 'sub parent{my $v=4;sub inner_a{$v}use Boundary;sub inner_b{++$v}print inner_a(),inner_b(),inner_a()}parent();parent();'],
  ['phase-first', 'my $v; BEGIN{$v=6}sub first{$v}use Boundary;sub second{++$v}print first(),second(),first();'],
  ['first-phase-second', 'my $v;sub first{$v}BEGIN{$v=4}sub second{++$v}print first(),second(),first();'],
  ['hash', 'my %v=(k=>4);sub first{$v{k}}use Boundary;sub second{++$v{k}}print first(),second(),first();'],
  ['distinct-scopes', 'my $x=1;sub first{$x}{my $x=2;use Boundary;sub second{$x}}print first(),second();'],
];
for (const [name, code] of cases) {
  test('M59 shared lexical across declarations ' + name, async () => {
    const perl = reference('m59-named-batches-' + name, code, {'lib/Boundary.pm': moduleCode});
    assert.equal(perl.status, 0, perl.stderr);
    const inputs = [source(code), {...source(moduleCode, 'lib/Boundary.pm'), kind: 'module'}];
    const machine = await ExecutionSession.create(metadata, imageText, inputs, {maxTstates: 180000000});
    const result = run(machine);
    assert.equal(result.exitCode, perl.status, result.stderr);
    assert.equal(result.stdout, perl.stdout);
    assert.equal(result.stderr, perl.stderr);
    assert.deepEqual(checkBankOwnership(machine.memory, s, {machineRoots: true}).problems, []);
  });
}

test('M59 restores pending nested captures before publishing their parent', async () => {
  const code = 'sub parent { my $v=4; sub first {$v} BEGIN {print "B"} sub second {++$v} print first(),second(),first() } parent(); parent();';
  const perl = reference('m59-nested-capture-snapshot', code);
  assert.equal(perl.status, 0, perl.stderr);
  const machine = await ExecutionSession.create(metadata, imageText, [source(code)], {maxTstates: 180000000});
  while (!machine.machine.stdout.length && !machine.machine.done) {
    machine.start('op');
    while (machine.status === 'running') machine.advance();
  }
  assert.equal(machine.status, 'paused');
  assert.equal(Buffer.from(machine.machine.stdout).toString(), 'B');
  machine.start('boundary');
  while (machine.status === 'running') machine.advance();
  const restored = await ExecutionSession.restore(metadata, imageText, await machine.save());
  const original = run(machine);
  const resumed = run(restored);
  assert.equal(original.exitCode, perl.status, original.stderr);
  assert.equal(original.stdout, perl.stdout);
  assert.equal(original.stderr, perl.stderr);
  assert.equal(resumed.exitCode, original.exitCode);
  assert.equal(resumed.tstates, original.tstates);
  assert.equal(resumed.stdout, original.stdout);
  assert.equal(resumed.stderr, original.stderr);
  assert.deepEqual(restored.memory.snapshot(), machine.memory.snapshot());
  assert.deepEqual(checkBankOwnership(restored.memory, s, {machineRoots: true}).problems, []);
});
