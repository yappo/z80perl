import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {execute,comparePerl,abi,image,ownershipInvariant,save} from './helpers.mjs';
import {ExecutionSession} from '../../build/m20/session.mjs';
const cases=JSON.parse(fs.readFileSync('tests/m20/substr-alias-cases.json'));
for(const c of cases)test('substring lvalue: '+c.name,()=>{
 if(c.name==='readonly'){execute('substr-constant-target',c.source,{code:23,message:'Z80 unsupported assignment target',compileError:true});comparePerl('substr-constant-target',c.source,c.stdout,{stderr:c.stderr,abnormal:true});return;}
 const code=c.status ? (c.stderr.startsWith('Modification') ? abi.E_READONLY : abi.E_SUBSTR) : 0;
 execute('substr-alias-'+c.name,c.source,{stdout:c.stdout,stderr:c.stderr,code});
 comparePerl('substr-alias-'+c.name,c.source,c.stdout,{stderr:c.stderr,abnormal:!!c.status});
});
for(const name of ['argument','repeat','reference','exit','nested','release','missing-array','missing-hash','two-aliases','join'])test('substring owners at every OP: '+name,()=>{
 const c=cases.find(c=>c.name===name);
 const s=new ExecutionSession({stage:'M20',symbols:abi,origin:image.origin,entry:image.entry},image.binary,c.source);
 do{s.start('op');while(s.status==='running')s.advance();const o=s.snapshot();if(o.phase>=2)ownershipInvariant(o,o.valueStack);}while(s.status==='paused');
 assert.equal(s.status,'normal');assert.equal(s.snapshot().stdout,c.stdout);
 if(name==='release'){assert.equal(s.snapshot().pool.live,0);assert.equal(s.snapshot().heap.used,0);}
});
after(()=>save('substr-alias'));

test('nested substring reference releases all owners after repeated writes',()=>{
 // The pinned Perl aborts on this exact repeated-write input. This is a Z80
 // ownership/safety test, not a claim of output equivalence to that abort.
 const source='{my $s="abcdef";my $r=\\substr(substr($s,1,4),1,2);$$r="XYZ";print $s,";",$$r;$$r="Z";print $s;}';
 const s=new ExecutionSession({symbols:abi,origin:image.origin,entry:image.entry},image.binary,source);
 do{s.start('op');while(s.status==='running')s.advance();const o=s.snapshot();if(o.phase>=2)ownershipInvariant(o,o.valueStack);}while(s.status==='paused');
 assert.equal(s.status,'normal');assert.equal(s.snapshot().pool.live,0);assert.equal(s.snapshot().heap.used,0);
});
