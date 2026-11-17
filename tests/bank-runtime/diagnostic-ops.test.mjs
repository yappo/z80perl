import test from 'node:test';
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import {program,run,constant,output,load,save,set,value} from './fixture.mjs';
import {record,buffer,u32,storedId} from '../bank-b4/inspect.mjs';
const op=(kind,flags=0)=>({kind,flags});
const stdout=f=>Buffer.from(f.machine.stdout).toString();
const stderr=f=>Buffer.from(f.machine.stderr).toString();
const reference=source=>{
 const r=spawnSync('build/m0/reference/perl-5.44.0/perl',['-Ibuild/m0/reference/perl-5.44.0/lib','-e','#line 1 "case.pl"\n'+source],{encoding:'utf8'});
 assert.equal(r.error,undefined);assert.equal(r.signal,null);return r;
};
const literal=x=>x===null?'undef':typeof x==='number'?String(x):JSON.stringify(x).replace(/\\u0000/g, '\\x00');
function diagnostic(values,{kind=25,marked=false,...settings}={}){
 const rows=[...(marked?[op(53)]:[]),...values.map((_,i)=>constant(i)),{kind,flags:marked?16:0,operand:values.length},constant(values.length),...output];
 return program([...values,'continued'],rows,settings);
}
function sourceLocation(row,{line=1,name='case.pl',foreign=false}={}){
 return `${value(name)}\nJP C,failed\n${save('probe_work+32')}\nCALL sv32_view\nCALL sv32_payload_id\n${save('probe_work+36')}\nCALL buf_retain\nJP C,failed
${load('0xE800')}\nCALL unit32_view\nLD DE,28\nADD HL,DE\nEX DE,HL\nLD HL,probe_work+36\nLD BC,4\nLDIR
${load('probe_work+32')}\nCALL sv32_release\nJP C,failed
${load('0xE800')}\nCALL unit32_new_location\nJP C,failed\n${save('probe_work+40')}\nCALL location32_view\n${foreign?'LD (HL),0':''}\nLD DE,4\nADD HL,DE\nEX DE,HL\n${set('probe_work+36',line)}\nLD HL,probe_work+36\nLD BC,4\nLDIR
${load('probe_ops+'+row*4)}\nCALL op32_view\nLD DE,20\nADD HL,DE\nEX DE,HL\nLD HL,probe_work+40\nLD BC,4\nLDIR`;
}
const live=f=>{f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);assert.equal(f.machine.done,false,f.machine.fault);};
for(const kind of [25,26])for(const values of [['hello'],['hello\n'],['hello\r\n'],['hello\r'],[''],[null],[-32768,':',0],['hello\n','',null],['hello\n','tail'],['\0']])test(`${kind===25?'WARN':'DIE'} emits evaluated arguments ${JSON.stringify(values)}`,()=>{
 const f=diagnostic(values,{kind});run(f,kind===26?35:0);
 const r=reference(`${kind===25?'warn':'die'} ${values.map(literal).join(',')}; print 'continued';`);
 assert.equal(stderr(f),r.stderr);assert.equal(stdout(f),r.stdout);assert.equal(r.status===0,kind===25);
});
for(const kind of [25,26])for(const values of [[],['a',null,4,'\n']])test(`marked ${kind} consumes a flattened list of ${values.length} arguments`,()=>{
 const f=diagnostic(values,{kind,marked:true});run(f,kind===26?35:0);
 const r=reference(`my @a=(${values.map(literal).join(',')}); ${kind===25?'warn':'die'} @a; print 'continued';`);
 assert.equal(stderr(f),r.stderr);assert.equal(stdout(f),r.stdout);
});
for(const line of [0,1,9,10,255,256,65535,65536,2147483648,4294967295])test(`diagnostic metadata line ${line} uses all 32 bits`,()=>{
 const f=diagnostic(['x'],{beforeContext:sourceLocation(1,{line,name:'unit-b.pl'})});run(f);
 assert.equal(stderr(f),line?`x at unit-b.pl line ${line}.\n`:'x.\n');
 if(line&&line<=2147483647)assert.equal(stderr(f),reference(`#line ${line} "unit-b.pl"\nwarn 'x';`).stderr);
});
test('a page-spanning filename is streamed from its unit-owned immutable buffer',()=>{
 const name={length:4097,byte:120,tailByte:112};
 const f=diagnostic(['x'],{beforeContext:sourceLocation(1,{line:65537,name})});run(f);
 assert.equal(stderr(f),'x at '+'x'.repeat(4096)+'p line 65537.\n');
});
test('a diagnostic streams more than 64 KiB and a trailing undef preserves the last LF',()=>{
 const f=diagnostic([{length:65537,byte:65,tailByte:10},null],{kind:26});run(f,35);
 assert.equal(stderr(f),'A'.repeat(65536)+'\n');assert.equal(stdout(f),'');
});
test('a foreign location is rejected before writing any output',()=>{
 const f=diagnostic(['x'],{beforeContext:sourceLocation(1,{foreign:true})});run(f,4);assert.equal(stderr(f),'');
});
for(const [rows,error] of [[[op(25)],16],[[{kind:26,operand:1}],11],[[{kind:25,operand:65536}],11],[[op(25,16)],18]])test(`invalid diagnostic range fails with ${error}`,()=>{
 const f=program([],rows);run(f,error);assert.equal(stderr(f),'');
});
test('repeated warnings reset the last-byte state and retain mutable variables',()=>{
 const f=program(['one\n','two'],[constant(0),{kind:5,binding:0,flags:1},op(24),{kind:3,binding:0},{kind:25,operand:1},constant(1),{kind:6,binding:0},op(24),{kind:3,binding:0},{kind:25,operand:1},{kind:3,binding:0},...output],{bindingRows:[{name:'$x'}]});
 run(f);const r=reference("my $x='one'.chr(10); warn $x; $x='two'; warn $x; print $x;");assert.equal(stderr(f),r.stderr);assert.equal(stdout(f),r.stdout);
});
test('DIE is sticky, preserves the lexical pad, and returns through all bank gates',()=>{
 const f=program([7,'stop'],[constant(0),{kind:5,binding:0,flags:1},op(24),constant(1),{kind:26,operand:1},constant(0),...output],{bindingRows:[{name:'$x'}],after:`${load('0xE804')}\nCALL exec32_run\nLD (0xE82A),A`});
 live(f);assert.equal(f.memory.read(0xE820),35);
 const context=record(f,'X32_NAMESPACE',storedId(f,0xE804)),page=context[0]|context[1]<<8,state=f.memory.peekPhysical(page,0,4096);
 assert.equal(state[0x14],0);assert.equal(state[0x16],35);assert.equal(u32(state,8),storedId(f,f.symbols.PROBE_OPS+16));
 const pad=record(f,'V32_NAMESPACE',u32(state,0x80)),vec=record(f,'VC_NAMESPACE',u32(pad,8)),entries=buffer(f,u32(vec,8));
 assert.equal(record(f,'V32_NAMESPACE',u32(entries,4))[8],7);
 assert.equal(f.memory.read(0xf000),0);assert.equal(f.machine.cpu.getState().registers.sp,0xfffe);
 run(f,35);assert.equal(f.memory.read(0xE82A),35);assert.equal(stderr(f),'stop at case.pl line 1.\n');assert.equal(stdout(f),'');
});
