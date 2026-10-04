import test from 'node:test';
import assert from 'node:assert/strict';
import { assembleSource, symbolsOf, MemoryController, standardMemoryProfile, PerlComputer } from '../../build/bank/tools.mjs';

function fixture(source, ramPages = 256) {
  const image = assembleSource(source), memory = new MemoryController(standardMemoryProfile(ramPages));
  for (const row of image.listing) for (let i = 0; i < row.bytes.length; i++) {
    const p = memory.locate(row.address + i); memory.load(p.page, p.offset, Uint8Array.of(row.bytes[i]));
  }
  return { image, memory, machine: new PerlComputer({ memory, entry: image.entry ?? image.origin ?? 0 }), symbols: symbolsOf(image) };
}
const end = 'XOR A\nOUT (0xF2),A\nHALT';

test('32-bit OP trace bytes survive a snapshot and keep token ports independent',()=>{
  const f=fixture(`ORG 0\nDI\nLD SP,0xFFFE\nLD A,128\nOUT (0xF9),A\nLD A,1\nOUT (0xF8),A\npartial:\nNOP
LD A,99\nOUT (0xF6),A\nOUT (0xF7),A\nLD A,254\nOUT (0xF3),A\nLD A,255\nOUT (0xF4),A
XOR A\nOUT (0xF8),A\nOUT (0xF9),A\nLD A,1\nOUT (0xF3),A\nXOR A\nOUT (0xF4),A\n${end}`);
  f.machine.advance(10000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.PARTIAL);
  assert.equal(f.machine.done,false);const restored=PerlComputer.restore(f.machine.snapshot());
  f.machine.run();restored.run();assert.equal(f.machine.termination,'normal');
  assert.deepEqual(f.machine.trace.map(t=>t.id),[0x8001fffe,1]);assert.deepEqual(restored.result(),f.machine.result());
});

for (let w = 0; w < 16; w++) test(`window ${w}: both ends, independent banks and readback on the Z80`, () => {
  const origin = w === 0 ? 0x1000 : 0, base = w * 4096, output = w === 14 ? 0xd000 : 0xe000, port = 0x80 + w * 2;
  const f = fixture(`ORG ${origin}\nENTRY ${origin}\nDI
LD A,${0x40 + w}\nOUT (${port}),A\nXOR A\nOUT (${port+1}),A
LD A,0x51\nLD (${base}),A\nLD A,0x62\nLD (${base+4095}),A
LD A,${0xc0 + w}\nOUT (${port}),A
LD A,0x73\nLD (${base}),A\nLD A,0x84\nLD (${base+4095}),A
LD A,${0x40 + w}\nOUT (${port}),A
LD A,(${base})\nLD (${output}),A\nLD A,(${base+4095})\nLD (${output+1}),A
IN A,(${port})\nLD (${output+2}),A\nIN A,(${port+1})\nLD (${output+3}),A\n${end}`);
  const before = f.memory.mapping; f.machine.run();
  assert.equal(f.machine.termination, 'normal', f.machine.fault);
  assert.deepEqual(f.memory.peekCpu(output, 4), Uint8Array.of(0x51, 0x62, 0x40+w, 0));
  assert.equal(f.memory.peekPhysical(0xc0+w)[0], 0x73);
  assert.equal(f.memory.peekPhysical(0xc0+w)[4095], 0x84);
  assert.deepEqual(f.memory.mapping.filter((_, i) => i !== w), before.filter((_, i) => i !== w));
});

test('two windows alias one physical page; boundary crossing uses the next selector', () => {
  const f=fixture(`ORG 0\nLD A,32\nOUT (0x8C),A\nOUT (0x8E),A
LD A,0x19\nLD (0x6000),A\nLD A,(0x7000)\nLD (0xE100),A
LD A,0x28\nLD (0x7FFF),A\nLD HL,(0x6FFF)\nLD (0xE101),HL\n${end}`);
  f.machine.run(); assert.equal(f.machine.termination, 'normal');
  assert.deepEqual(f.memory.peekCpu(0xe100,3),Uint8Array.of(0x19,0x28,0x19));
});

test('255 to 256 exposes intermediate page zero and retains full I/O addresses', () => {
  const f=fixture(`ORG 0\nLD A,255\nOUT (0x8C),A
LD A,(0x6000)\nLD (0xE100),A\nXOR A\nOUT (0x8C),A
LD A,(0x6000)\nLD (0xE101),A\nLD A,1\nOUT (0x8D),A
LD A,(0x6000)\nLD (0xE102),A\n${end}`,512);
  for(const [p,v] of [[0,33],[255,11],[256,22]]) f.memory.load(p,0,Uint8Array.of(v));
  f.machine.run();
  assert.deepEqual(f.memory.peekCpu(0xe100,3),Uint8Array.of(11,33,22));
  assert.deepEqual(f.machine.io.slice(0,3).map(e=>e.mapping[6]),[255,0,256]);
  assert.equal(f.machine.io[0].address,0xff8c);
});

test('ROM and missing pages ignore writes; each incomplete multiwindow update is visible', () => {
  const f=fixture(`ORG 0
LD A,0x7F\nOUT (0x8D),A\nLD A,12\nLD (0x6000),A
LD A,(0x6000)\nLD (0xE100),A\nLD A,0x80\nOUT (0x8D),A
LD A,0x66\nLD (0x6000),A\nLD A,(0x6000)\nLD (0xE101),A
LD A,8\nOUT (0x8C),A\nLD A,9\nOUT (0x8E),A\n${end}`);
  f.memory.load(0x8006,0,Uint8Array.of(0x44)); f.machine.run();
  assert.deepEqual(f.memory.peekCpu(0xe100,2),Uint8Array.of(255,0x44));
  assert.deepEqual(f.machine.io.filter(e=>e.port<0xa0).map(e=>e.mapping.slice(6,8)),[[0x7f06,7],[0x8006,7],[0x8008,7],[0x8008,9]]);
});

test('hardware permits remapping the code being executed', () => {
  const f=fixture(`ORG 0\nLD A,2\nOUT (0x80),A\nnext:\nLD A,99\nOUT (0xF0),A\n${end}`);
  const replacement=assembleSource(`ORG ${f.symbols.NEXT}\nLD A,42\nOUT (0xF0),A\n${end}`);
  for(const r of replacement.listing) if(r.bytes.length) f.memory.load(0x8002,r.address,Uint8Array.from(r.bytes));
  f.machine.run(); assert.deepEqual(f.machine.stdout,[42]); assert.equal(f.memory.mapping[0],0x8002);
});

const transactions = `ORG 0\nDI\nLD SP,0xFFFE\nLD A,25\nOUT (0x8C),A\nIN A,(0x8C)\nLD (0x6000),A\nIN A,(0x70)\nOUT (0xF0),A\nIN A,(0x70)\nOUT (0xF1),A\n${end}`;
test('one-T-state slices and repeated observation do not duplicate bus side effects', () => {
  const full=fixture(transactions), sliced=fixture(transactions);
  let a=0,b=0;
  full.machine.options.readIo=()=>++a; sliced.machine.options.readIo=()=>++b;
  full.machine.run();
  while(!sliced.machine.done) { sliced.machine.advance(1); sliced.machine.observe(); sliced.machine.observe(); }
  assert.equal(a,2); assert.equal(b,2); assert.equal(sliced.machine.ioReads,3);
  assert.deepEqual(sliced.machine.result(),full.machine.result());
  assert.deepEqual(sliced.memory.snapshot(),full.memory.snapshot());
  assert.equal(sliced.machine.writes.get(25*4096),1);
});

test('snapshot at every verified instruction boundary preserves partial selectors and execution', () => {
  const f=fixture(`ORG 0\nDI\nLD SP,0xFFFE\nLD A,0x80\nOUT (0x8D),A\nLD A,9\nOUT (0x8C),A\nIN A,(0x8D)\nOUT (0xF0),A\n${end}`);
  const saves=[];
  while(!f.machine.done) {
    const state=f.machine.cpu.getState();
    if(!state.queueDepth && !state.halted) saves.push(f.machine.snapshot());
    f.machine.advance(1);
  }
  assert.ok(saves.some(s=>s.memory.mapping[6]===0x8006));
  assert.ok(saves.length>=10);
  for(const save of saves) {
    const resumed=PerlComputer.restore(save).run();
    assert.deepEqual(resumed.result(),f.machine.result());
    assert.deepEqual(resumed.memory.snapshot(),f.memory.snapshot());
  }
});

test('snapshot rejects instruction interiors, EI and unknown consuming devices', () => {
  const f=fixture('ORG 0\nEI\nNOP\nHALT');
  f.machine.advance(1); assert.throws(()=>f.machine.snapshot(),/boundary/);
  f.machine.advance(100,m=>!m.cpu.getState().queueDepth);
  assert.throws(()=>f.machine.snapshot(),/boundary/);
  const g=fixture('ORG 0\nNOP'); g.machine.options.readIo=()=>1;
  assert.throws(()=>g.machine.snapshot(),/boundary/);
});

test('reset changes selectors and CPU; power-on alone clears RAM', () => {
  const f=fixture(`ORG 0\nLD A,42\nLD (0x7000),A\nOUT (0x8C),A\n${end}`);
  f.machine.run(); f.machine.reset();
  assert.deepEqual(f.memory.mapping,standardMemoryProfile().reset);
  assert.equal(f.memory.read(0x7000),42); assert.equal(f.machine.cpu.getState().registers.pc,0);
  assert.equal(new MemoryController().read(0x7000),0);
});

test('invalid profiles and snapshots fail before execution; observations are detached', () => {
  assert.throws(()=>new MemoryController({...standardMemoryProfile(),version:2}));
  assert.throws(()=>new MemoryController({...standardMemoryProfile(),ranges:[{first:1,count:4,kind:'ram'},{first:4,count:1,kind:'rom'}]}));
  const memory=new MemoryController(), saved=memory.snapshot();
  saved.pages[1]=saved.pages[0]; assert.throws(()=>MemoryController.restore(saved));
  const s=memory.snapshot(); s.pages[0].bytes=new Uint8Array(3); assert.throws(()=>MemoryController.restore(s));
  const mapping=memory.mapping; mapping[0]=0; const bytes=memory.peekPhysical(3); bytes[0]=42;
  assert.equal(memory.mapping[0],0x8000); assert.equal(memory.read(0x3000),0);
  assert.throws(()=>memory.load(65535,0,Uint8Array.of(1)));
});

test('RAM/ROM kind comes from installed profile, not the selector high bit', () => {
  const profile={version:1,pageBytes:4096,ranges:[{first:0x9000,count:1,kind:'ram'},{first:1,count:1,kind:'rom'}],reset:Array(16).fill(0x9000)};
  const memory=new MemoryController(profile); memory.write(0,7); assert.equal(memory.read(0x1000),7);
  memory.output(0x80,1); memory.output(0x81,0); memory.write(0,9); assert.equal(memory.read(0),255);
});

test('browser bundle executes the same CPU bus implementation as Node', async () => {
  const {PerlComputer:BrowserMachine}=await import('../../build/bank/browser-machine.mjs');
  const f=fixture(transactions.replaceAll('IN A,(0x70)','IN A,(0x8C)'));
  const browser=BrowserMachine.restore(f.machine.snapshot()).run(); f.machine.run();
  assert.deepEqual(browser.result(),f.machine.result());
  assert.deepEqual(browser.memory.snapshot(),f.memory.snapshot());
});

test('built-in input FIFO is consumed once across one-T-state slices and boundary restore',()=>{
  const source=`ORG 0\nDI\nLD SP,0xFFFE\nIN A,(0xE1)\nOUT (0xF0),A\nIN A,(0xE0)\nOUT (0xF0),A\nIN A,(0xE0)\nOUT (0xF0),A\nIN A,(0xE1)\nOUT (0xF0),A\n${end}`;
  // Construct the device through the same module as the bundled machine so
  // instanceof validation cannot hide a duplicate module instance.
  const a=fixture(source),b=fixture(source);
  const saved=a.machine.input.snapshot();saved.bytes=Uint8Array.of(0,255);
  a.machine.input=a.machine.input.constructor.restore(saved);b.machine.input=b.machine.input.constructor.restore(saved);
  const snapshots=[];
  while(!b.machine.done){const s=b.machine.cpu.getState();if(!s.queueDepth&&!s.halted)snapshots.push(b.machine.snapshot());b.machine.advance(1);b.machine.observe();}
  a.machine.run();assert.deepEqual(a.machine.stdout,[1,0,255,0]);assert.deepEqual(a.machine.result(),b.machine.result());
  for(const snapshot of snapshots){const restored=PerlComputer.restore(snapshot).run();assert.deepEqual(restored.result(),a.machine.result());assert.equal(restored.input.position,2);}
  assert.ok(snapshots.some(s=>s.input.position===1));a.machine.reset();assert.equal(a.machine.input.position,0);
});
