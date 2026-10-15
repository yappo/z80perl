import test from 'node:test';
import assert from 'node:assert/strict';
import {fixture,add,call,pause,owners,release,root,readU32} from './fixture.mjs';
import {measureCapacity} from '../../tools/bank/capacity.mjs';
const module=(name,text)=>({name,kind:'module',bytes:Buffer.from(text)});
const text=f=>Buffer.from(f.machine.stdout).toString();
const inc=(f,v)=>{
 const globals=v.vector(readU32(v.get('V32',root(f,'M32_GLOBAL')),8));
 const row=globals.find(r=>Buffer.from(v.buffer(readU32(r))).toString()==='%INC');
 const gv=v.get('V32',readU32(row,4)),gp=v.get('V32',readU32(gv,12));
 const hashId=readU32(v.vector(readU32(gp,8))[2]);
 return v.vector(readU32(v.get('V32',hashId),8)).map(r=>[Buffer.from(v.buffer(readU32(r))).toString(),v.get('V32',readU32(r,4))[0]]);
};
const failed=`${call('machine32_enter')}\nCALL machine32_source\nLD (0xE854),A\n${call('machine32_restore')}`;
for(const [name,body,status,entry] of [['false','package A;sub f{3}$main::n++;0;',40,[]],['die','package A;sub f{3}$main::n++;die "bad\\n";',35,[['A.pm',0]]],['syntax','package A;sub f{3}my ;',29,[['A.pm',0]]]])test('M26 failure '+name+' preserves published definitions and cleans private owners',()=>{
 const f=fixture([module('lib/A.pm',body),'require A;','print A::f(),defined $n?$n:0;'],`${add}\n${failed}\n${add}\nlive:\nNOP`);
 pause(f);assert.equal(f.memory.read(0xE854),status);const v=owners(f);assert.deepEqual(inc(f,v),entry);assert.equal(text(f),name==='syntax'?'30':'31');measureCapacity(f.memory,f.symbols);release(f);
});
test('M26 nested false result removes the child key and leaves the outer module failed',()=>{
 const f=fixture([module('lib/A.pm','require B;1;'),module('lib/B.pm','0;'),'require A;'],`${add}\n${add}\n${failed}\nlive:\nNOP`);pause(f);assert.equal(f.memory.read(0xE854),40);const v=owners(f);assert.deepEqual(inc(f,v),[['A.pm',0]]);release(f);
});
test('M26 false module can load again while a failed module refuses retry',()=>{
 const f=fixture([module('lib/A.pm','$n++;0;'),'require A;','require A;','print $n;'],`${add}\n${failed}\n${failed}\n${add}\nlive:\nNOP`);pause(f);assert.equal(f.memory.read(0xE854),40);assert.equal(text(f),'2');owners(f);release(f);
});
test('M26 direct missing path releases its retained filename',()=>{
 const f=fixture(['require "./missing.pm";'],`${failed}\nlive:\nNOP`);pause(f);assert.equal(f.memory.read(0xE854),39);owners(f);release(f);
});
test('M26 empty @INC directory prefixes a slash, as in Perl',()=>{
 const f=fixture([module('/A.pm','print 7;1;'),'@INC=("");require A;'],`${add}\n${add}\nlive:\nNOP`);pause(f);assert.equal(text(f),'7');owners(f);release(f);
});
for(const ns of ['U32','V32','VC','BF','CC32','X32'])test('M26 loading cleans up after '+ns+' identity allocation fails',()=>{
 const f=fixture([module('lib/A.pm','sub f{3}1;'),'require A;'],`${add}\n${call('machine32_enter')}\n${call('input32_unit')}\n${call('machine32_compile')}\n${call('machine32_execute')}\nLD HL,(${ns}_NAMESPACE+4)\nLD (0xE858),HL\nLD HL,(${ns}_NAMESPACE+6)\nLD (0xE85A),HL\nLD HL,0\nLD (${ns}_NAMESPACE+4),HL\nLD (${ns}_NAMESPACE+6),HL\nCALL module32_drive\nLD (0xE854),A\nLD HL,(0xE858)\nLD (${ns}_NAMESPACE+4),HL\nLD HL,(0xE85A)\nLD (${ns}_NAMESPACE+6),HL\n${call('machine32_restore')}\nlive:\nNOP`);
 pause(f);assert.equal(f.memory.read(0xE854),7);owners(f);measureCapacity(f.memory,f.symbols);release(f);
});
for(const depth of [3,24])test('M26 '+depth+' nested modules use managed frames and release every page',()=>{
 const inputs=Array.from({length:depth},(_,i)=>module(`lib/M${i}.pm`,i+1===depth?'print "leaf";1;':`require M${i+1};1;`));inputs.push('require M0;print "done";');
 const f=fixture(inputs,`${Array(depth+1).fill(add).join('\n')}\nlive:\nNOP`,{pages:512,maxTstates:600_000_000});pause(f);assert.equal(text(f),'leafdone');owners(f);measureCapacity(f.memory,f.symbols);release(f);assert.ok(0xfffe-f.machine.minSp<256);console.log(JSON.stringify({depth,cpuStackBytes:0xfffe-f.machine.minSp,tstates:f.machine.cpu.getState().tstates}));
});
test('M26 require parses a source larger than 64 KiB without host parsing',()=>{
 const body='#'+'x'.repeat(65537-10)+'\nprint 7;1;';
 const f=fixture([module('lib/A.pm',body),'require A;'],`${add}\n${add}\nlive:\nNOP`,{pages:256,maxTstates:600_000_000});pause(f);assert.equal(text(f),'7');owners(f);release(f);
});
