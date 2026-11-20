import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership,readU32} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m32/reference.mjs';
const items=[
 ['bits','my $a="ABCD";my $b="abcd";print $a|$b;',116,'BY32_INDEX',1],
 ['vec','my $s="abc";vec($s,2,8)=68;print $s;',57,'VG32_NUMBER',68],
 ['sprintf','my $n=8;print sprintf("%080d",$n);',124,'BY32_INDEX',65],
 ['pack','my @a=(1..70);print unpack("H*",pack("C*",@a));',125,'BY32_INDEX',65],
 ['unpack','my $s="ABCD";print unpack("H*",$s);',126,'BY32_INDEX',2],
];
for(const [name,code,op,field,value] of items)test('M32 snapshot inside '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100_000_000});a.start();
 a.machine.advance(100_000_000,m=>m.phase===3&&m.memory.peekCpu(s.X32_OP,1)[0]===op&&(field==='VG32_NUMBER'?m.memory.peekCpu(s[field],2).reduce((n,b,i)=>n+b*256**i,0):readU32(m.memory.peekCpu(s[field],4)))===value);
 assert.equal(a.machine.done,false);a.pause();run(a,'boundary');const b=await ExecutionSession.restore(metadata,imageText,await a.save());
 const first=run(a),second=run(b),ref=reference('snapshot-'+name,code);assert.equal(first.status,'normal',first.stderr);assert.equal(first.stdout,ref.stdout);assert.equal(second.tstates,first.tstates);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual([...b.machine.stdout],ref.stdoutBytes);assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
for(const [name,code,op,field,value] of items.filter(x=>x[0]!=='vec'))test('M32 allocation failure inside '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100_000_000});a.start();
 a.machine.advance(100_000_000,m=>m.phase===3&&m.memory.peekCpu(s.X32_OP,1)[0]===op&&!m.cpu.getState().queueDepth);
 assert.equal(a.machine.done,false);for(let i=0;i<4;i++)a.memory.write(s.V32_NAMESPACE+4+i,0);
 a.machine.run();assert.equal(a.machine.exitCode,7);assert.equal(a.machine.fault,null);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
for(const [code,out] of [
 ['print ~0,":",-1>>1,":",1<<16,":",1<<-16;','18446744073709551615:9223372036854775807:65536:0'],
 ['print 0xffff,":",0x10000,":",sprintf("%u",-1),":",unpack("n",pack("n",-1));','65535:65536:18446744073709551615:65535'],
 ['my $s="";vec($s,32767,16)=0x1234;print length($s),":",vec($s,32767,16);','65536:4660'],
])test('M39 widens the former M32 signed16 boundary: '+code,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100_000_000});const r=run(a);assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,out);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
for(const [name,code] of [
 ['wide-chr','print chr(256);'],
 ['wide-escape','print "\\x{100}";'],
 ['pack-long','print pack("L",1);'],
 ['mixed-bit-and','print "1"&1;'],
])test('M32 supported byte operation '+name,async()=>{
 const ref=reference('supported-'+name,code);
 assert.equal(ref.status,0,ref.stderr);
 const session=await ExecutionSession.create(metadata,imageText,[source(code)]);
 const result=run(session);
 assert.equal(result.status,'normal',result.stderr);
 assert.deepEqual([...session.machine.stdout],ref.stdoutBytes);
 assert.equal(result.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(session.memory,s,{machineRoots:true}).problems,[]);
});
for(const code of ['print vec("A",0,32);','my $s="A";vec($s,-1,8)=2;','print sprintf("%f",1);','print sprintf(q{%2$d},1);','print unpack("U","A");'])test('M32 rejects unsupported byte operation: '+code,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100_000_000});const r=run(a);assert.equal(r.status,'abnormal');assert.equal(r.stdout,'');assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
test('M32 compiler scratch does not overlap names or parser frames',()=>{
 // These areas hold live data simultaneously: an expression can force lexer
 // lookahead while earlier reductions remain on the inline parser stack.
 const ranges=[['range',s.CC32_RANGE_ID,s.CC32_RANGE_BUFFER+4],['byte lexer',s.BL32_BASE,s.BL32_VALUE+2],['names',s.CC32_NAME_CACHE,s.CC32_NAME_CACHE+128],['parser',s.PS32_INLINE,s.PS32_INLINE+512]];
 for(let i=0;i<ranges.length;i++)for(let j=i+1;j<ranges.length;j++)assert.ok(ranges[i][2]<=ranges[j][1]||ranges[j][2]<=ranges[i][1],`${ranges[i][0]} overlaps ${ranges[j][0]}`);
});
for(const [name,code,op,pc,field,value] of [
 ['growing format','my $n=8;print sprintf("%080d",$n);',124,'FORMAT32_PUT','BY32_INDEX',64],
 ['vec write','my $s="abc";vec($s,2,8)=68;print $s;',57,'VEC32_NEW_BUFFER',null,0],
])test('M32 rolls back partial buffer allocation during '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100_000_000});a.start();
 const image=JSON.parse(imageText),page=image.kernel.symbolPages[pc]+(s[pc]>=0x3000?1:0);
 a.machine.advance(100_000_000,m=>m.phase===3&&m.memory.peekCpu(s.X32_OP,1)[0]===op&&!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===s[pc]&&m.memory.locate(s[pc]).page===page&&(!field||readU32(m.memory.peekCpu(s[field],4))===value));
 assert.equal(a.machine.done,false);for(let i=0;i<4;i++)a.memory.write(s.V32_NAMESPACE+4+i,0);
 a.machine.run();assert.equal(a.machine.exitCode,7);assert.equal(a.machine.fault,null);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
test('M32 failing optional folds remain catchable at runtime',async()=>{
 const code='eval{pack("X1")};print "after:",length($@)>0,":",sprintf("%d",3);';
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100_000_000});const r=run(a);assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,'after:1:3');assert.equal(r.stderr,'');assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
