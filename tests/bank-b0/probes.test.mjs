import test from 'node:test';
import assert from 'node:assert/strict';
import { ProbeMachine, ProbeMemory } from '../../build/bank-b0/tools.mjs';
import { fixture, gateProbe, copyProbe, resolveProbe, measured } from '../../tools/bank-b0/probes.mjs';

const word = (m, a) => m.read(a) | (m.read(a + 1) << 8);
test('inline descriptor forwards HL/DE as well as AF/BC/IX/IY and restores nested results', () => {
  for (let flags=0;flags<256;flags++) {
    const f=gateProbe({inline:true,flags,entry:0x2ff0}), mapping=[...f.memory.mapping]; f.machine.run();
    assert.deepEqual([word(f.memory,0xe110),word(f.memory,0xe112),word(f.memory,0xe114),word(f.memory,0xe116),word(f.memory,0xe118),word(f.memory,0xe11a)],
      [0x3700|flags,0x1122,0x3344,0x5566,0x77aa,0x66bb]);
    const r=f.machine.cpu.getState().registers;
    assert.deepEqual([r.a,r.f,r.b,r.c,r.d,r.e,r.h,r.l,r.ix,r.iy,r.sp],
      [0x5a,flags,0xa1,0xb2,0xc3,0xd4,0x56,0x78,0x9876,0x5432,0xfffe]);
    assert.deepEqual([...f.memory.mapping],mapping);
    assert.ok(f.machine.io.every(e=>e.pc<0x2000));
    assert.ok(f.machine.writes.filter(w=>w.address>=0xf000).every(w=>w.page===15));
  }
});
for (const bad of [{page:0x8000},{page:0x803f},{page:0x7fff},{entry:0x1fff},{entry:0x4000},{depth:32},{sp:0xf040}]) {
  test(`inline gate rejects ${JSON.stringify(bad)} before mapping`,()=>{
    const f=gateProbe({inline:true,...bad});f.machine.run();
    assert.deepEqual(f.machine.io.map(e=>[e.port,e.value]),[[0xf2,81]]);
  });
}
test('two 4 KiB code windows: nested calls cross the CPU page boundary and restore both windows', () => {
  for (let flags = 0; flags < 256; flags++) {
    const f = gateProbe({ pair: true, flags, entry: 0x2ff0 }), mapping = [...f.memory.mapping];
    f.machine.run();
    const r = f.machine.cpu.getState().registers;
    assert.deepEqual([r.a,r.f,r.b,r.c,r.d,r.e,r.h,r.l,r.ix,r.iy,r.sp],
      [0x5a,flags,0xa1,0xb2,0xc3,0xd4,0x56,0x78,0x9876,0x5432,0xfffe]);
    assert.equal(word(f.memory, 0xe110), 0x3700 | flags);
    assert.deepEqual([...f.memory.mapping], mapping);
    assert.equal(f.machine.io.length, 16);
    assert.deepEqual(f.machine.io.slice(0,4).map(e=>e.mapping.slice(2,4)), [[2,3],[0x8002,3],[0x8002,3],[0x8002,0x8003]]);
  }
});
test('pair gate rejects an incomplete installed pair before changing a selector', () => {
  const f = gateProbe({pair:true,page:0x803f}); f.machine.run();
  assert.deepEqual(f.machine.io.map(e=>[e.port,e.value]), [[0xf2,81]]);
});
for (const pageBytes of [4096, 8192]) {
  for (const nested of [false, true]) test(`${pageBytes}: gate ${nested ? 'nested' : 'single'} restores mapping and callee results for all AF flags`, () => {
    for (let flags = 0; flags < 256; flags++) {
      const f = gateProbe({ pageBytes, nested, flags });
      const original = [...f.memory.mapping];
      f.machine.run();
      const r = f.machine.cpu.getState().registers;
      assert.deepEqual([r.a, r.f, r.b, r.c, r.d, r.e, r.h, r.l, r.ix, r.iy, r.sp],
        [0x5a, flags, 0xa1, 0xb2, 0xc3, 0xd4, 0x56, 0x78, 0x9876, 0x5432, 0xfffe]);
      assert.equal(word(f.memory, 0xe110), 0x3700 | flags);
      assert.equal(word(f.memory, 0xe112), 0x1122);
      assert.equal(word(f.memory, 0xe114), 0x3344);
      assert.equal(word(f.memory, 0xe116), 0x5566);
      assert.deepEqual([...f.memory.mapping], original);
      assert.equal(f.memory.read(0xe000), 0);
    }
  });
  for (const bad of [{ page: 0x8000 }, { page: 0x1234 }, { page: 0x8040 }, { entry: 0x1fff },
    { entry: 0x2000 + pageBytes }, { depth: 32 }, { sp: 0xf040 }]) {
    test(`${pageBytes}: Z80 gate rejects ${JSON.stringify(bad)} before mapping`, () => {
      const f = gateProbe({ pageBytes, ...bad });
      f.machine.run();
      assert.equal(f.machine.io.length, 1);
      assert.equal(f.machine.io[0].port, 0xf2);
      assert.equal(f.machine.io[0].value, 81);
    });
  }
  test(`${pageBytes}: recursive machine calls hit Z80 depth guard`, () => {
    const f = gateProbe({ pageBytes, recurse: true });
    f.machine.run();
    assert.equal(f.memory.read(0xe000), 32);
    assert.equal(f.machine.io.at(-1).value, 81);
    assert.equal(f.machine.io.filter(e => e.port !== 0xf2).length, 64);
  });
  for (const chunked of [false, true]) for (const length of [0, 1, 64, 4095, 4096, 4097, 8193]) test(`${pageBytes}: Z80 copies ${length} bytes across unequal boundaries (${chunked ? 'chunks' : 'bytes'})`, () => {
    const f = copyProbe({ pageBytes, length, chunked }), mapping = [...f.memory.mapping];
    const result = measured(f, 'BANK_COPY_END');
    const actual = Uint8Array.from({ length }, (_, i) => {
      const pos = f.destOffset + i;
      return f.memory.pages.get(f.destPage + Math.floor(pos / pageBytes)).bytes[pos % pageBytes];
    });
    assert.deepEqual(actual, f.expected);
    const destinationWrites=f.machine.writes.filter(w=>w.page>=f.destPage && w.page<f.destPage+16);
    assert.equal(destinationWrites.length,length);
    assert.ok(destinationWrites.every((w,i)=>(w.page-f.destPage)*pageBytes+w.offset===f.destOffset+i));
    assert.deepEqual([...f.memory.mapping], mapping);
    assert.equal(f.machine.cpu.getState().registers.sp, 0xfffe);
    assert.ok(result.tstates > 0);
  });
  for (const bits of [16, 32]) for (const id of (bits === 16 ? [1, 255, 256, 65535] : [1, 255, 256, 65535, 65536, 0x12345678, 0xffffffff])) {
    test(`${pageBytes}: ${bits}-bit directory walk ${id}`, () => {
      const f = resolveProbe({ pageBytes, bits, id }), mapping = [...f.memory.mapping];
      f.machine.run();
      const r = f.machine.cpu.getState().registers;
      assert.equal((r.h << 8) | r.l, 0x2a);
      assert.equal((r.d << 8) | r.e, 0x321);
      assert.deepEqual([...f.memory.mapping], mapping);
      assert.equal(r.sp, 0xfffe);
    });
  }
}

test('each byte OUT exposes its intermediate page, and full I/O address remains observable', () => {
  const f = fixture(`ORG 0
DI
LD SP,0xFFFE
LD A,0x12
OUT (0x8C),A
LD A,0
OUT (0x8D),A
LD A,0x34
OUT (0x8C),A
partial:
LD A,(0x6000)
LD (0xE100),A
IN A,(0x8C)
LD (0xE101),A
LD A,1
OUT (0x8D),A
LD A,(0x6000)
LD (0xE102),A
HALT`);
  f.memory.load(0x34, 0, Uint8Array.of(0x7b));
  f.machine.run();
  assert.deepEqual(f.machine.io.map(e => e.mapping[6]), [0x12, 0x12, 0x34, 0x134]);
  assert.equal(f.machine.io[2].address, 0x348c);
  assert.equal(f.memory.read(0xe100), 0x7b);
  assert.equal(f.memory.read(0xe101), 0x34);
  assert.equal(f.memory.read(0xe102), 0xff);
});

test('Z80 crosses physical page 255 to 256 on a 2 MiB profile', () => {
  const f=fixture(`ORG 0
DI
LD SP,0xFFFE
LD A,255
OUT (0x8C),A
LD A,(0x6000)
LD (0xE100),A
LD A,0
OUT (0x8C),A
LD A,(0x6000)
LD (0xE101),A
LD A,1
OUT (0x8D),A
LD A,(0x6000)
LD (0xE102),A
LD A,0x77
LD (0x6000),A
HALT`, {ramPages:512});
  f.memory.load(255,0,Uint8Array.of(0x11));
  f.memory.load(0,0,Uint8Array.of(0x33));
  f.memory.load(256,0,Uint8Array.of(0x22));
  f.machine.run();
  assert.deepEqual([f.memory.read(0xe100),f.memory.read(0xe101),f.memory.read(0xe102)],[0x11,0x33,0x22]);
  assert.equal(f.memory.pages.get(256).bytes[0],0x77);
  assert.equal(f.memory.pages.get(255).bytes[0],0x11);
  assert.deepEqual(f.machine.io.map(e=>e.mapping[6]),[255,0,256]);
});

test('boundary snapshots preserve partially written selection and resume on the same T-state timeline', () => {
  const f = fixture(`ORG 0
DI
LD SP,0xFFFE
LD A,0x34
OUT (0x8C),A
partial: LD A,1
OUT (0x8D),A
LD A,(0x6000)
LD (0xE100),A
LD A,7
OUT (0xF0),A
HALT`);
  f.machine.run(m => m.cpu.getState().queueDepth === 0 && m.cpu.getState().registers.pc === f.symbols.PARTIAL);
  const saved = f.machine.snapshot(), restored = ProbeMachine.restore(saved);
  assert.equal(restored.memory.mapping[6], 0x34);
  f.machine.run(); restored.run();
  assert.deepEqual(restored.cpu.getState(), f.machine.cpu.getState());
  assert.deepEqual(restored.io, f.machine.io);
  assert.deepEqual(restored.memory.snapshot(), f.machine.memory.snapshot());
});

for (const inline of [false,true]) test(`every disabled-interrupt instruction boundary of the nested call can resume (inline=${inline})`, () => {
  const original = gateProbe({inline}); original.machine.run();
  const f = gateProbe({inline}); let count = 0;
  while (!f.machine.cpu.getState().halted) {
    if (!f.machine.cpu.getState().queueDepth) {
      const clone = ProbeMachine.restore(f.machine.snapshot()); clone.run();
      assert.deepEqual(clone.cpu.getState(), original.machine.cpu.getState());
      assert.deepEqual(clone.io, original.machine.io);
      assert.deepEqual(clone.memory.snapshot(), original.machine.memory.snapshot());
      count++;
    }
    f.machine.tick();
  }
  assert.ok(count > 100);
});

test('existing substr scratch helpers remain resident and bracket a banked call without corrupting its return frame', () => {
  const f=fixture(`CPU_STACK_MIN EQU 0xF000
M20_STATE_BASE EQU 0xE200
STR_SCRATCH_END EQU 0xE22E
ORG 0
DI
LD SP,0xFFFE
LD BC,0x1122
LD DE,0x3344
LD HL,0x5566
LD IX,0x7788
LD IY,0x99AA
CALL m19_save_scratch
CALL bank_call
DW 0x8002,0x2000
CALL m19_restore_scratch
HALT
ORG 0x100
INCLUDE "gateway-inline.inc"
error_cpu_stack: JP bank_error
ORG 0x400
INCLUDE "../shared/substr-alias-state.inc"`);
  for (let i=0;i<46;i++) f.memory.write(0xe200+i,i+1);
  // Banked body changes the scratch that the existing resident helper saved.
  const body=fixture('ORG 0x2000\nLD A,0xFF\nLD (0xE200),A\nRET').image;
  f.memory.load(0x8002,0,body.binary); f.machine.run();
  assert.deepEqual(Array.from({length:46},(_,i)=>f.memory.read(0xe200+i)),Array.from({length:46},(_,i)=>i+1));
  assert.equal(f.machine.cpu.getState().registers.sp,0xfffe);
  assert.deepEqual(f.machine.io.filter(e=>e.port===0xf2),[]);
});

test('snapshot rejects incomplete instructions and enabled interrupts', () => {
  const f = fixture('ORG 0\nEI\nNOP\nHALT');
  f.machine.tick();
  assert.throws(() => f.machine.snapshot(), /instruction boundary/);
  f.machine.run(m => !m.cpu.getState().queueDepth);
  assert.throws(() => f.machine.snapshot(), /instruction boundary/);
});

test('reset only resets selectors; ROM and absent-page writes have no effect', () => {
  const m = new ProbeMemory();
  m.write(0x6000, 0x12); m.write(0, 0);
  assert.equal(m.read(0), 0xff);
  m.output(0x8c, 0xff); m.output(0x8d, 0xff); m.write(0x6000, 0x34);
  assert.equal(m.read(0x6000), 0xff);
  m.reset(); assert.equal(m.read(0x6000), 0x12);
});
