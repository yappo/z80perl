import test from 'node:test';
import assert from 'node:assert/strict';
import {allocatorFixture,word} from './fixture.mjs';
import {record,pv,u32,storedId} from './inspect.mjs';
import {load,save,set,value,perl} from '../bank-runtime/fixture.mjs';
// Probe owners live in the reserved tail of driver RAM, outside runtime scratch.
const options={pages:128,scratchBytes:128,maxTstates:500_000_000,extraIncludes:['record.inc','vector.inc','value.inc','array.inc','hash.inc','value-copy.inc','element-alias.inc','unit.inc','code.inc','binding.inc','value-stack.inc']};
const init='LD HL,128\nCALL mm_init\nCALL mm_small_init\nCALL buf_init\nCALL vec_init\nCALL sv32_init';
const release=at=>`${load(at)}\nCALL sv32_release\nJP C,failed`;
const finish='XOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A\nHALT';
const range=(offset,length,flags)=>`${set('SB32_OFFSET',offset)}\n${set('SB32_COUNT',length)}\nLD A,${flags}\nLD (SB32_FLAGS),A`;
const live=f=>{f.machine.advance(500_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);assert.equal(f.machine.done,false,f.machine.fault);};
const free=f=>{f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);assert.equal(word(f.memory,f.symbols.V32_NAMESPACE+8),0);};
const str=(f,at)=>Buffer.from(pv(f,storedId(f,at))).toString();
const setup=`${init}\n${value('abcdef')}\n${save('0x4F80')}\n${range(1,2,4)}\n${load('0x4F80')}\nCALL substr32_new\nJP C,failed\n${save('0x4F84')}\n${value('XYZ')}\n${save('0x4F88')}`;
const write=`${load('0x4F88')}\n${save('V32_SOURCE_ID')}\n${load('0x4F84')}\nCALL sv32_assign\nLD (0xE820),A`;
const cleanup=`${release('0x4F80')}\n${release('0x4F84')}\n${release('0x4F88')}\n${finish}`;

// Flat PV writes require one result SV. Nested aliases still exercise the
// traversal/conversion rollback path. Test both under the same ID limits.
for(const nested of [false,true])for(const [namespace,extra] of [['V32_NAMESPACE',0],['V32_NAMESPACE',1],['V32_NAMESPACE',2],['V32_NAMESPACE',3],['V32_NAMESPACE',4],['BF_NAMESPACE',0]])test(`${nested?'nested':'flat'} substr write with ${namespace} allowing ${extra} more IDs`,()=>{
 const nest=nested?`${range(0,2,4)}\n${load('0x4F84')}\nCALL substr32_new\nJP C,failed\n${save('0x4F8C')}\n${release('0x4F84')}\n${load('0x4F8C')}\n${save('0x4F84')}`:'';
 const f=allocatorFixture(`${setup}\n${nest}\n${set(namespace+'+4',extra?0x100000000-extra:0)}\n${write}\nlive:\nNOP\n${cleanup}`,options);
 const succeeds=!nested&&namespace==='V32_NAMESPACE'&&extra>=1;
 live(f);assert.equal(f.memory.read(0xE820),succeeds?0:7);assert.equal(str(f,0x4F80),succeeds?'aXYZdef':'abcdef');const alias=record(f,'V32_NAMESPACE',storedId(f,0x4F84));assert.equal(u32(alias,12),nested?0:1);assert.equal(u32(alias,16),succeeds?3:2);free(f);
});

for(const depth of [8,128])test(`a ${depth}-deep substring chain reads, writes and releases without CPU recursion`,t=>{
 const f=allocatorFixture(`${init}\n${value('abc')}\n${save('0x4F80')}\nCALL sv32_retain\n${save('0x4F84')}\nLD BC,${depth}
chain:\nPUSH BC\n${range(0,0,0)}\n${load('0x4F84')}\nCALL substr32_new\nJP C,failed\nPUSH DE\nPUSH HL\n${release('0x4F84')}\nPOP HL\nPOP DE\n${save('0x4F84')}\nPOP BC\nDEC BC\nLD A,B\nOR C\nJP NZ,chain
${load('0x4F84')}\nCALL substr32_read\nJP C,failed\n${save('0x4F8C')}\n${value('X')}\n${save('0x4F88')}\nLD IX,0x1234\nLD IY,0xABCD\n${write}\nLD (0xE824),IX\nLD (0xE826),IY
${load('0x4F84')}\nCALL substr32_read\nJP C,failed\n${save('0x4F90')}\nlive:\nNOP\n${cleanup}`,options);
 live(f);assert.equal(f.memory.read(0xE820),0);assert.equal(str(f,0x4F80),'X');assert.equal(str(f,0x4F90),'X');assert.equal(word(f.memory,0xE824),0x1234);assert.equal(word(f.memory,0xE826),0xabcd);free(f);assert.ok(65534-f.machine.minSp<200);t.diagnostic(JSON.stringify({depth,tstates:f.machine.cpu.getState().tstates,cpuStackBytes:65534-f.machine.minSp}));
});

test('failed substring record creation returns its temporary target owner',()=>{
 const f=allocatorFixture(`${init}\n${value('abc')}\n${save('0x4F80')}\n${set('V32_NAMESPACE+4',0)}\n${range(0,1,4)}\n${load('0x4F80')}\nCALL substr32_new\nLD (0xE820),A\nlive:\nNOP\n${release('0x4F80')}\n${finish}`,options);
 live(f);assert.equal(f.memory.read(0xE820),7);const v=record(f,'V32_NAMESPACE',storedId(f,0x4F80));assert.equal(u32(v,4),1);free(f);
});

test('the substring read entry rejects an ordinary scalar without returning a freed value',()=>{
 const f=allocatorFixture(`${init}\n${value('abc')}\n${save('0x4F80')}\nCALL substr32_read\nLD (0xE820),A\nlive:\nNOP\n${release('0x4F80')}\n${finish}`,options);
 live(f);assert.equal(f.memory.read(0xE820),9);assert.equal(str(f,0x4F80),'abc');free(f);
});

for(const pages of [64,128])test(`substring replacement with two 65537-byte inputs respects a ${pages}-page RAM profile`,()=>{
 const f=allocatorFixture(`${init.replace('128',String(pages))}\n${value({length:65537,byte:65})}\n${save('0x4F80')}\n${range(1,1,4)}\n${load('0x4F80')}\nCALL substr32_new\nJP C,failed\n${save('0x4F84')}\n${value({length:65537,byte:88})}\n${save('0x4F88')}\n${write}\nlive:\nNOP\n${cleanup}`,{...options,pages});
 live(f);assert.equal(f.memory.read(0xE820),pages===64?1:0);assert.equal(str(f,0x4F80),pages===64?'A'.repeat(65537):'A'+'X'.repeat(65537)+'A'.repeat(65535));
 f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),pages-17);
});

// Perl keeps the original negative-offset flag after its unsigned magnitude
// underflows. Its effective signed position then becomes positive. Preserve
// that behavior with an explicit sign, not a host-width unsigned wrap.
for(const [first,second] of [['',''],['','X'],['X',''],['X','XYZ']])test(`negative-origin omitted range crosses zero after writes ${JSON.stringify([first,second])}`,()=>{
 const f=allocatorFixture(`${init}\n${value('abc')}\n${save('0x4F80')}\n${range(1,0,1)}\n${load('0x4F80')}\nCALL substr32_new\nJP C,failed\n${save('0x4F84')}
${value(first)}\n${save('0x4F88')}\n${write}\nJP C,failed\n${release('0x4F88')}
${value(second)}\n${save('0x4F88')}\n${write}\nJP C,failed\n${release('0x4F88')}
${value('abcdef')}\n${save('0x4F88')}\n${save('V32_SOURCE_ID')}\n${load('0x4F80')}\nCALL sv32_assign\nJP C,failed
${load('0x4F84')}\nCALL substr32_read\nJP C,failed\n${save('0x4F90')}\nlive:\nNOP\n${cleanup}`,options);
 live(f);assert.equal(f.memory.read(0xE820),0);const expected=perl(`my $s="abc";my $r=\\substr($s,-1);$$r=${JSON.stringify(first)};$$r=${JSON.stringify(second)};$s="abcdef";print $$r;`);assert.equal(str(f,0x4F90),expected);free(f);
});

test('a negative-origin range can cross back from a positive position to a negative one',()=>{
 const f=allocatorFixture(`${init}\n${value('abc')}\n${save('0x4F80')}\n${range(1,0,1)}\n${load('0x4F80')}\nCALL substr32_new\nJP C,failed\n${save('0x4F84')}\n${value('')}\n${save('0x4F88')}\n${write}\nJP C,failed\n${write}\nJP C,failed\n${release('0x4F88')}
${value('abcdef')}\n${save('0x4F88')}\n${save('V32_SOURCE_ID')}\n${load('0x4F80')}\nCALL sv32_assign\nJP C,failed\n${release('0x4F88')}
${value('1234567')}\n${save('0x4F88')}\n${write}\nJP C,failed\n${load('0x4F84')}\nCALL substr32_read\nJP C,failed\n${save('0x4F90')}\nlive:\nNOP\n${cleanup}`,options);
 live(f);assert.equal(str(f,0x4F80)+':'+str(f,0x4F90),perl('my $s="abc";my $r=\\substr($s,-1);$$r="";$$r="";$s="abcdef";$$r="1234567";print "$s:$$r";'));const alias=record(f,'V32_NAMESPACE',storedId(f,0x4F84));assert.equal(alias[1],1);assert.equal(u32(alias,12),1);free(f);
});

for(const budget of [0,1])test(`short substr traversal needs no new vector ID with budget ${budget}`,()=>{
 const f=allocatorFixture(`${setup}\n${set('VC_NAMESPACE+4',budget?0xffffffff:0)}\n${write}\nlive:\nNOP\n${cleanup}`,options);
 live(f);assert.equal(f.memory.read(0xE820),0);assert.equal(str(f,0x4F80),'aXYZdef');free(f);
});
for(const depth of [5,17])test(`substr traversal at depth ${depth} recovers when its work vector cannot be allocated`,()=>{
 const f=allocatorFixture(`${init}\n${value('abc')}\n${save('0x4F80')}\nCALL sv32_retain\n${save('0x4F84')}\nLD BC,${depth}
chain:\nPUSH BC\n${range(0,0,0)}\n${load('0x4F84')}\nCALL substr32_new\nJP C,failed\nPUSH DE\nPUSH HL\n${release('0x4F84')}\nPOP HL\nPOP DE\n${save('0x4F84')}\nPOP BC\nDEC BC\nLD A,B\nOR C\nJP NZ,chain
${value('X')}\n${save('0x4F88')}\n${set('VC_NAMESPACE+4',0)}\n${write}\nlive:\nNOP\n${cleanup}`,options);
 live(f);assert.equal(f.memory.read(0xE820),7);assert.equal(str(f,0x4F80),'abc');free(f);
});
