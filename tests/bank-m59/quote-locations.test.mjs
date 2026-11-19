import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,metadata,imageText,source,run} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
test('M59 quote modifiers and shared-token builtins retain OP source lines',async()=>{
 const code=String.raw`my$x="a.b";
my$q=quotemeta($x);
my$u=ucfirst($x);
my$z="$x:\Q$x\E";
my$b=($x xor 0);
if(0){wait;}
print $q,":",$u,":",$z,":",$b;`;
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:160000000});
 run(a,'compile');const r=a.observe({maxRows:1024});
 assert.equal(r.status,'paused',r.stderr);assert.deepEqual(r.issues,[]);
 assert.deepEqual(r.ops.filter(o=>!o.line).map(o=>({id:o.id,kind:o.kind})),[]);
 for(const[kind,lines]of [[172,[2,4]],[173,[3]],[170,[5]],[171,[6]]])assert.deepEqual(r.ops.filter(o=>o.kind===kind).map(o=>o.line),lines,`OP ${kind}`);
 const p=reference('m59-quote-locations',code),q=run(a);
 assert.equal(q.exitCode,p.status,q.stderr);assert.equal(q.stdout,p.stdout);assert.equal(q.stderr,p.stderr);
});
