import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {createBankMachine} from '../../tools/bank/run.mjs';
import {ByteInput,PerlComputer,loadBankImage} from '../../build/bank/tools.mjs';
import {readU32,checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const image=JSON.parse(fs.readFileSync(process.env.BANK_IMAGE_PATH??'build/bank/runtime/image.json')),s=image.kernel.symbols;
for(const [source,code,text,line=1] of [
 ['print 1/0;',14,'Illegal division by zero'],
 ['print "x"+1;',9,'Z80 numeric type error'],
 ['sub f{$_[0]++} f(1);',10,'Modification of a read-only value attempted'],
 ['last;',25,'Can\'t "last" outside a loop block'],
 ['next;',25,'Can\'t "next" outside a loop block'],
 ['redo;',25,'Can\'t "redo" outside a loop block'],
 ['missing();',24,'Undefined subroutine &main::missing called'],
 ['return 1;',20,"Can't return outside a subroutine"],
 ['my $r; $r->();',21,"Can't use an undefined value as a subroutine reference"],
 ['my ;',29,'Z80 syntax error'],
 ['print "x";\nprint +;',29,'Z80 syntax error',2],
 ['warn "x";',0,'x'],['die "x";',35,'x'],
 ['my $s="abc";substr($s,9,1)="x";',19,'substr outside of string'],
 ['my @a=(2,1);my $x=sort @a;',27,'Z80 sort requires list or void context'],
])test('resident boot reports a Z80 diagnostic for '+source,()=>{
 const m=createBankMachine(image,source,{name:'named-input.pl',traceLimit:0}).run();
 assert.equal(m.fault,null);assert.equal(m.exitCode,code);assert.equal(Buffer.from(m.stderr).toString(),`${text} at named-input.pl line ${line}.\n`);
 assert.equal(m.cpu.getState().registers.sp,0xfffe);assert.equal(m.memory.read(0xf000),0);
 assert.deepEqual(checkBankOwnership(m.memory,s,{machineRoots:true}).problems,[]);
});
// kind=run, name length=1, source length=3, name A and only one source byte B.
for(const bytes of [new Uint8Array(),Uint8Array.of(0,1,0),Uint8Array.of(0,1,0,0,0,3,0,0,0,65,66)])test('Z80 loader detects truncated software frame '+bytes.length,()=>{
 const m=new PerlComputer({memory:loadBankImage(image),input:new ByteInput(bytes),maxTstates:20_000_000,traceLimit:0}).run();
 assert.equal(m.fault,null);assert.equal(m.exitCode,36);assert.equal(Buffer.from(m.stderr).toString(),'Z80 truncated source input at case.pl line 1.\n');
 assert.equal(m.memory.mapping[8],8);
 assert.deepEqual(checkBankOwnership(m.memory,s,{machineRoots:true}).problems,[]);
 assert.equal(readU32(m.memory.peekCpu(s.M32_UNIT,4)),0);
 assert.equal(readU32(m.memory.peekCpu(s.M32_COMPILER,4)),0);
 assert.equal(readU32(m.memory.peekCpu(s.M32_EXECUTION,4)),0);
});
test('insufficient installed RAM fails through a Z80 status before parsing',()=>{
 const m=createBankMachine(image,'print 1;',{ramPages:17,traceLimit:0}).run();assert.equal(m.exitCode,1);assert.equal(m.stdout.length,0);assert.equal(m.phase,0);
});
