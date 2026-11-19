import {spawnSync} from 'node:child_process';
import path from 'node:path';
import assert from 'node:assert/strict';
import test from 'node:test';
import {ExecutionSession, imageText, metadata, source, run, s} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';

const perl = path.resolve('build/m0/reference/perl-5.44.0/perl');
const cases = [
  ['raw-wide', '$@=chr(256); warn; warn $@;'],
  ['raw-latin1', 'my $s=chr(233); utf8::upgrade($s); $@=$s; warn; warn $s;'],
  ['mixed-list', 'warn chr(233),chr(256),"\\n";'],
  ['utf8-stderr', 'binmode STDERR, ":utf8"; $@=chr(256); warn; warn chr(233),"\\n";'],
  ['encoding-stderr', 'binmode STDERR, ":encoding(UTF-8)"; $@=chr(256); warn;'],
  ['warn-hook', '$SIG{__WARN__}=sub { print ord($_[0]),":",length($_[0]),"\\n" }; warn chr(256),"\\n";'],
  ['nested-hook', '$SIG{__WARN__}=sub { warn $_[0] }; warn chr(256),"\\n";'],
  ['disabled', 'BEGIN { ${^WARNING_BITS}="" } warn chr(256),"\\n";'],
  ['fatal', 'BEGIN { ${^WARNING_BITS}="\\xff" x 21 } eval { $@=chr(256); warn; print "unreachable" }; print $@;'],
  ['fatal-die-hook', 'BEGIN { ${^WARNING_BITS}="\\xff" x 21 } $SIG{__DIE__}=sub { print "D:",$_[0] }; eval { warn chr(256) }; print $@;'],
  ['redirected-stderr', 'open(STDERR,">&STDOUT") or die; warn chr(256),"\\n";'],
  ['unicode-categories', 'binmode STDERR,":utf8"; warn chr(0x110000).chr(0xd800).chr(0xfdd0),"\\n";'],
  ['fatal-character-layer', 'BEGIN { ${^WARNING_BITS}="\\xff" x 21 } binmode STDERR,":utf8"; $SIG{__DIE__}=sub { print "D:",$_[0] }; eval { warn chr(0xd800) }; print $@;'],
  ['localized-stderr', '{ local *STDERR; warn chr(256) } binmode STDERR,":utf8"; { local *STDERR; warn chr(256) }'],
  ['empty-utf8', '$@="";utf8::upgrade($@); $SIG{__WARN__}=sub { print utf8::is_utf8($_[0])?1:0 }; warn;'],
  ['closed-stderr', 'close STDERR; $!=0; my $r=warn "x"; print $r,":",0+$!;'],
  ['empty-string', '$@="previous"; warn ""; warn "","";'],
];

for (const [name, code] of cases) test('warn output '+name, async () => {
  const ref = spawnSync(perl, ['-I'+path.join(path.dirname(perl),'lib'), '-e', '#line 1 "case.pl"\n'+code], {
    env: Object.fromEntries(Object.entries(process.env).filter(([key]) => !key.startsWith('PERL'))),
  });
  assert.ifError(ref.error);
  const machine = await ExecutionSession.create(metadata, imageText, [source(code)], {maxTstates: 200_000_000});
  const result = run(machine);
  assert.equal(result.exitCode, ref.status, result.stderr);
  assert.deepEqual(Buffer.from(machine.machine.stderr), ref.stderr);
  assert.deepEqual(Buffer.from(machine.machine.stdout), ref.stdout);
  assert.deepEqual(checkBankOwnership(machine.memory, s, {machineRoots:true}).problems, []);
});
