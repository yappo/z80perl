import test from 'node:test';
import assert from 'node:assert/strict';
import {fixture,add,call,pause,owners,release,load,save,root,readU32} from './fixture.mjs';
import {value} from '../bank-runtime/fixture.mjs';
import {measureCapacity} from '../../tools/bank/capacity.mjs';
const module=(name,source)=>({name,kind:'module',bytes:Buffer.from(source)});
const filename=name=>`${value(name)}\n${save('0xE850')}\nCALL sv32_view\nCALL sv32_payload_id`;
const dropName=`${load('0xE850')}\nCALL sv32_release\nJP C,failed`;
const open=name=>`${call('machine32_enter')}\n${filename(name)}\n${call('module32_open')}\n${dropName}`;
const evaluate=call('machine32_compile')+'\n'+call('machine32_execute');
const text=f=>Buffer.from(f.machine.stdout).toString();
test('Z80 rejects an unknown input role before allocating a unit',()=>{
 const f=fixture([],`${call('machine32_enter')}\nCALL machine32_source\nLD (0xE854),A\n${call('machine32_restore')}\nlive:\nNOP`,{rawInput:Uint8Array.of(2)});
 pause(f);assert.equal(f.memory.read(0xE854),36);assert.equal(root(f,'M32_UNIT'),0);owners(f);release(f);
});
test('module registration keeps unparsed original bytes and all physical allocations are accounted for',()=>{
 const source='unsupported syntax kept as input';
 const f=fixture([module('lib/A.pm',source)],add+'\nlive:\nNOP');pause(f);const v=owners(f);measureCapacity(f.memory,f.symbols);
 assert.equal(text(f),'');assert.equal(v.all.get('CC32').size,0);assert.equal(v.all.get('X32').size,0);
 const page=f.memory.read(f.symbols.M32_MODULE_PAGE)|(f.memory.read(f.symbols.M32_MODULE_PAGE+1)<<8),catalog=readU32(f.memory.peekPhysical(page,0,4));
 const rows=v.vector(readU32(v.get('V32',catalog),8));assert.equal(rows.length,1);
 assert.equal(Buffer.from(v.buffer(readU32(rows[0]))).toString(),'lib/A.pm');
 const pv=v.get('V32',readU32(rows[0],4));assert.equal(Buffer.from(v.buffer(readU32(pv,8))).toString(),source);release(f);
});
test('Z80 catalogue lookup creates a fresh unit and preserves the calling closure',()=>{
 const f=fixture([module('lib/A.pm','print 7;sub child{9}1;'),'my $n=1;$c=sub{++$n};','print $c->(),child();'],`${add}\n${add}\n${open('lib/A.pm')}\n${evaluate}\n${call('machine32_restore')}\n${add}\nlive:\nNOP`);
 pause(f);owners(f);measureCapacity(f.memory,f.symbols);assert.equal(text(f),'729');release(f);
});
test('replacing a registered source retains an already compiled closure and loads the new bytes',()=>{
 const f=fixture([module('A.pm','my $x=1;$c=sub{++$x};'),module('A.pm','print $c->();')],`${add}\n${open('A.pm')}\n${evaluate}\n${call('machine32_restore')}\n${add}\n${open('A.pm')}\n${evaluate}\n${call('machine32_restore')}\nlive:\nNOP`);
 pause(f);owners(f);assert.equal(text(f),'2');release(f);
});
test('a missing exact filename reports absence and restores the previous state',()=>{
 const f=fixture([module('A.pm','print 99;'),'print 1;'],`${add}\n${add}\n${call('machine32_enter')}\n${filename('B.pm')}\nCALL module32_open\nLD (0xE854),A\n${dropName}\n${call('machine32_restore')}\nlive:\nNOP`);
 pause(f);owners(f);assert.equal(f.memory.read(0xE854),39);assert.equal(text(f),'1');release(f);
});
for(const n of [4097,65537])test(`catalogue source of ${n} bytes survives dropping the registration unit`,()=>{
 const source='#'+'x'.repeat(n-10)+'\nprint 7;';assert.equal(source.length,n);
 const f=fixture([module('A.pm',source),'print 1;'],`${add}\n${add}\n${open('A.pm')}\n${evaluate}\n${call('machine32_restore')}\nlive:\nNOP`,{pages:256,maxTstates:600_000_000});
 pause(f);owners(f);measureCapacity(f.memory,f.symbols);assert.equal(text(f),'17');release(f);
});

for(const ns of ['V32_NAMESPACE','VC_NAMESPACE','BF_NAMESPACE'])test('registration failure releases transient owners when '+ns+' is exhausted',()=>{
 const f=fixture([module('A.pm','print 7;')],`${call('machine32_enter')}\n${call('input32_unit')}\nLD HL,0\nLD (${ns}+4),HL\nLD (${ns}+6),HL\nCALL module32_register\nLD (0xE854),A\nlive:\nNOP`);
 pause(f);assert.equal(f.memory.read(0xE854),7);owners(f);measureCapacity(f.memory,f.symbols);release(f);
});
test('unit allocation failure after catalogue lookup releases both acquired buffers',()=>{
 const f=fixture([module('A.pm','print 7;')],`${add}\n${call('machine32_enter')}\n${filename('A.pm')}\nPUSH DE\nPUSH HL\nLD HL,0\nLD (U32_NAMESPACE+4),HL\nLD (U32_NAMESPACE+6),HL\nPOP HL\nPOP DE\nCALL module32_open\nLD (0xE854),A\n${dropName}\n${call('machine32_restore')}\nlive:\nNOP`);
 pause(f);assert.equal(f.memory.read(0xE854),7);owners(f);measureCapacity(f.memory,f.symbols);release(f);
});
test('malformed module retains exact original input and releases parser state on restore',()=>{
 const f=fixture([module('A.pm','my ;')],`${add}\n${open('A.pm')}\nCALL machine32_compile\nLD (0xE854),A\n${call('machine32_restore')}\nlive:\nNOP`);
 pause(f);assert.equal(f.memory.read(0xE854),29);owners(f);release(f);
});
