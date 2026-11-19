import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const cases=[
 ['long-name','#line 8 "'+('a'.repeat(300))+'.pl"\nprint __FILE__,":",__LINE__;warn "x";'],
 ['constants','#line 8 "example.pl"\nprint __FILE__,":",__LINE__;'],
 ['unquoted','# line 12 test.pl\nprint __FILE__,":",__LINE__;'],
 ['name-retained','#line 12 "first.pl"\nprint __FILE__,":",__LINE__,";";\n#line 50\nprint __FILE__,":",__LINE__;'],
 ['old-location','#line 8 "first.pl"\nsub a{warn "a"}\n#line 20 "second.pl"\na();warn "b";'],
 ['caller','sub f{my @c=caller;print $c[1],":",$c[2]}\n#line 27 "caller.pl"\nf();'],
 ['zero','#line 0 "zero.pl"\nprint __FILE__,":",__LINE__;'],
 ['invalid-comment','#l\nprint "one";\n#line nope\nprint "two";\n#line 8 "name" extra\nprint __LINE__;'],
 ['indented',' #line 8 "ignored.pl"\nprint __FILE__,":",__LINE__;'],
 ['eval','eval qq(#line 8 "inner.pl"\nwarn "inner";);print __FILE__,":",__LINE__;'],
];
for(const [name,code] of cases)test('M59 line directive '+name,async()=>{
 const p=reference('m59-line-'+name,code);assert.equal(p.status,0,p.stderr);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180000000}),r=run(a);
 assert.equal(r.exitCode,p.status,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
