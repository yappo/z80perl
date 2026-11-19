import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run} from '../bank-b6/fixture.mjs';
test('M59 clock native functions and OP source lines are displayed',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('Time::HiRes::bootstrap();\nmy$r=\\&CORE::time;\nprint $r->(),time;\nsleep 0;')],{maxTstates:150000000});
 a.machine.clock.now=()=>1000;const r=run(a);assert.equal(r.exitCode,0,r.stderr);
 const v=a.observe({maxRows:1024});assert.deepEqual(v.issues,[]);
 for(const name of ['Time::HiRes::time','Time::HiRes::gettimeofday','Time::HiRes::bootstrap','CORE::time'])assert(v.values.some(s=>s.nativeMethod===name),name);
 assert(v.ops.filter(o=>o.kind===162).every(o=>o.line===3));
 assert(v.ops.some(o=>o.kind===162));assert(v.ops.some(o=>o.kind===163&&o.line===4));
});
