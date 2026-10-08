import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {createBankMachine} from '../../tools/bank/run.mjs';
import {perl} from '../bank-runtime/fixture.mjs';
import {readU32,checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const image=JSON.parse(fs.readFileSync('build/bank/runtime/image.json'));
for(const [name,source] of [
 ['example',fs.readFileSync('examples/m22/lists.pl','utf8')],
 ['600 assigned elements crossing stack pages','my @a;my $n=0;while($n<=600){$a[$n]=$n;$n++}(undef,my @p)=@a;print scalar @p,":",$p[0],":",$p[599];'],
])test('M22 standard loader executes '+name+' with checked ownership',()=>{
 const m=createBankMachine(image,source,{traceLimit:0,maxTstates:300_000_000}).run();
 assert.equal(m.fault,null);assert.equal(m.exitCode,0);
 assert.equal(Buffer.from(m.stdout).toString(),perl(source));assert.equal(m.stderr.length,0);
 assert.deepEqual(checkBankOwnership(m.memory,image.kernel.symbols,{machineRoots:true}).problems,[]);
});

// Fail after a snapshot has already been published. Both original owners and
// partial copies must remain valid until the ordinary runtime cleanup.
for(const target of ['($x,$y,$z)','(undef,$x,$y)'])test('M22 releases partial late snapshots on SV exhaustion: '+target,()=>{
 const s=image.kernel.symbols;
 const m=createBankMachine(image,`$x=0;$y=0;$z=0;${target}=(1,2,3);print 99;`,{traceLimit:0,maxTstates:100_000_000});
 m.advance(100_000_000,m=>m.phase===3 && m.memory.peekCpu(s.X32_OP,1)[0]===58 && readU32(m.memory.peekCpu(s.X32_LIST_CURSOR,4))>0 && !m.cpu.getState().queueDepth);
 assert.equal(m.done,false);assert.equal(m.memory.peekCpu(s.X32_OP,1)[0],58);
 assert.deepEqual(checkBankOwnership(m.memory,s,{machineRoots:true}).problems,[]);
 for(let i=0;i<4;i++)m.memory.write(s.V32_NAMESPACE+4+i,0);
 m.run();assert.equal(m.fault,null);assert.equal(m.exitCode,7);assert.equal(m.stdout.length,0);
 assert.deepEqual(checkBankOwnership(m.memory,s,{machineRoots:true}).problems,[]);
});
