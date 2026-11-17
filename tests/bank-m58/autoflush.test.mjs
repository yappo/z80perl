import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';import {reference} from '../../tools/m41/reference.mjs';import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
for(const[name,code]of [
 ['explicit-print','select FOO;$|=1;print STDOUT $|;'],
 ['numeric','for my$v(0,1,-1,0.1,0.9,1.1,"0.0"){ $|=$v;print $|;}'],
 ['flags','$|=1;print $|;my$o=select STDERR;print $|;$|=1;select $o;print $|;'],
 ['local','$|=1;{local$|=0;print $|;}print $|;'],
 ['local-select','$|=1;{local$|=0;select STDERR;$|=1;}print $|;select STDOUT;print $|;'],
 ['restore-die','$|=1;eval{local$|=0;die "x\\n"};print $|;'],
 ['duplicate','$|=1;open(my$f,">&STDOUT");my$o=select $f;print $|;$|=1;select$o;print $|;close$f;'],
])test('M58 autoflush '+name,async()=>{
 const ref=reference('m58-flush-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000}),r=run(a);assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
