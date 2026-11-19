import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';

const cases = [
  ['quoted-array', 'my @a=(7); print "${a[0]}";'],
  ['quoted-hash', 'my %h=(x=>8); print "(${h{x}})";'],
  ['nested', 'my $i=0; my @a=({k=>4}); print "${a[$i]{k}}[0]";'],
  ['quoted-index', 'my %h=(z=>2); my $k="z"; print "${h{qq($k)}}";'],
  ['outside', 'my @a=(7); ${a[0]}++; print ${a[0]};'],
  ['separate-name', 'my $a="z"; my @a=(9); print "${a}[0]/${a[0]}";'],
  ['expression', 'my $x=7; my $r=\\$x; print "${$r}";'],
];
for (const [name,code] of cases) {
  test('M59 braced scalar element '+name,async()=>{
    const p=reference('m59-braced-element-'+name,code);
    assert.equal(p.status,0,p.stderr);
    const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:125000000});
    const r=run(a);
    assert.equal(r.exitCode,p.status,r.stderr);
    assert.equal(r.stdout,p.stdout);
    assert.equal(r.stderr,p.stderr);
    assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
  });
}
