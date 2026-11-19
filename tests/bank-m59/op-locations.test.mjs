import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,metadata,imageText,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';

test('M59 new builtin OPs retain their source lines',async()=>{
 const code='my $t = time;\nsleep(0);\nmy $u=uc("abc");\nmy $l=lc("ABC");\nmy $r=reverse("ab");\nif(0){alarm 0;}\nprint "$u:$l:$r";\nchop($u);\nchomp($l);\nexit 0;';
 const p=reference('m59-builtin-locations',code);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150000000});
 run(a,'compile');const r=a.observe({maxRows:1024});
 assert.equal(r.status,'paused',r.stderr);
 assert.deepEqual(r.issues,[]);
 assert.deepEqual(r.ops.filter(o=>!o.line).map(o=>({id:o.id,kind:o.kind})),[]);
 for(const [kind,line]of [[162,1],[163,2],[164,3],[168,4],[165,5],[167,6],[169,8],[160,9],[166,10]])assert.deepEqual(r.ops.filter(o=>o.kind===kind).map(o=>o.line),[line],`OP ${kind}`);
 const done=run(a);assert.equal(done.exitCode,p.status,done.stderr);assert.equal(done.stdout,p.stdout);assert.equal(done.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
