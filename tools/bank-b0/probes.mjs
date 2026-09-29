import { assembleSource, symbolsOf, ProbeMemory, ProbeMachine } from '../../build/bank-b0/tools.mjs';

export function configuration(pageBytes) {
  const port = base => 0x80 + 2 * base / pageBytes;
  return `FIRST_CODE_PAGE EQU ${8192 / pageBytes}
ROM_PAGE_COUNT EQU ${262144 / pageBytes}
CODE_LOW_PORT EQU ${port(0x2000)}
CODE_HIGH_PORT EQU ${port(0x2000) + 1}
CODE_END_HIGH EQU ${(0x2000 + pageBytes) / 256}
SOURCE_LOW_PORT EQU ${port(0x6000)}
SOURCE_HIGH_PORT EQU ${port(0x6000) + 1}
SOURCE_END_HIGH EQU ${(0x6000 + pageBytes) / 256}
DEST_LOW_PORT EQU ${port(0x8000)}
DEST_HIGH_PORT EQU ${port(0x8000) + 1}
DEST_END_HIGH EQU ${(0x8000 + pageBytes) / 256}
DIRECTORY_LOW_PORT EQU ${port(0xA000)}
DIRECTORY_HIGH_PORT EQU ${port(0xA000) + 1}
`;
}
export function fixture(source, { pageBytes = 4096, ramPages = 1048576 / pageBytes } = {}) {
  const image = assembleSource(configuration(pageBytes) + source, 'runtime/bank-b0/probe.asm');
  const memory = new ProbeMemory({ pageBytes, ramPages, romPages: 262144 / pageBytes });
  memory.loadVisible(image);
  return { image, symbols: symbolsOf(image), memory, machine: new ProbeMachine(memory, { entry: image.entry }) };
}
export const hex = n => `0x${n.toString(16)}`;

export function gateProbe({ pageBytes = 4096, nested = true, flags = 0xd5, page, entry = 0x2000,
  depth = 0, sp = 0xfffe, recurse = false, empty = false, pair = false, inline = false } = {}) {
  if (inline) pair = true;
  if (pair && pageBytes !== 4096) throw Error('Pair probe requires 4 KiB');
  const first = 0x8000 + 8192 / pageBytes, second = first + (pair ? 2 : 1);
  const f = fixture(`ORG 0
ENTRY start
start: DI
LD SP,${sp}
LD A,${depth}
LD (0xE000),A
LD BC,0x1122
LD IX,0x3344
LD IY,0x5566
LD HL,${(0x37 << 8) | flags}
PUSH HL
POP AF
LD HL,${inline ? 0x77aa : page ?? first}
LD DE,${inline ? 0x66bb : entry}
call_site: CALL bank_call
${inline ? `DW ${page ?? first},${entry}` : ''}
finished: HALT
ORG 0x100
INCLUDE "${inline ? 'gateway-inline' : pair ? 'gateway-pair' : 'gateway'}.inc"
`, { pageBytes });
  const result = `LD BC,0xA1B2
LD DE,0xC3D4
LD IX,0x9876
LD IY,0x5432
LD HL,${(0x5a << 8) | flags}
PUSH HL
POP AF
LD HL,0x5678
RET`;
  const target = entry >= 0x2000 && entry < 0x2000 + pageBytes * (pair ? 2 : 1) ? entry : 0x2000;
  const bank1 = assembleSource(`ORG ${target}
LD (0xE118),HL
LD (0xE11A),DE
PUSH AF
POP HL
LD (0xE110),HL
LD (0xE112),BC
LD (0xE114),IX
LD (0xE116),IY
${nested || recurse ? inline ? `CALL ${f.symbols.BANK_CALL}
DW ${recurse ? first : second},${target}
RET` : `LD HL,${recurse ? first : second}
LD DE,${target}
CALL ${f.symbols.BANK_CALL}
RET` : result}
`, 'bank-one.asm');
  const load = (page, bytes) => {
    const offset = target - 0x2000;
    for (let i = 0; i < bytes.length; i++) f.memory.load(page + Math.floor((offset+i)/pageBytes),
      (offset+i)%pageBytes, bytes.subarray(i,i+1));
  };
  load(first, empty ? Uint8Array.of(0xc9) : bank1.binary);
  load(second, assembleSource(`ORG ${target}\n${result}`, 'bank-two.asm').binary);
  f.bankImages = [{page:first,entry:target,bytes:empty ? Uint8Array.of(0xc9) : bank1.binary},
    {page:second,entry:target,bytes:assembleSource(`ORG ${target}\n${result}`, 'bank-two.asm').binary}];
  return f;
}

export function copyProbe({ pageBytes = 4096, length = 4097, sourceOffset = pageBytes - 7,
  destOffset = pageBytes - 13, chunked = false } = {}) {
  const sourcePage = 0x20, destPage = 0x60;
  const f = fixture(`ORG 0
DI
LD SP,0xFFFE
LD HL,${sourcePage}
LD (0xE010),HL
LD HL,${destPage}
LD (0xE012),HL
LD HL,${0x6000 + sourceOffset}
LD DE,${0x8000 + destOffset}
LD BC,${length}
call_site: CALL bank_copy
finished: HALT
ORG 0x100
INCLUDE "${chunked ? 'copy-chunked' : 'copy'}.inc"
`, { pageBytes });
  const expected = Uint8Array.from({ length }, (_, i) => (i * 73 + (i >> 8) + 17) & 255);
  for (let i = 0; i < length; i++) {
    const index = sourceOffset + i;
    f.memory.load(sourcePage + Math.floor(index / pageBytes), index % pageBytes, expected.subarray(i, i + 1));
  }
  return { ...f, expected, destPage, destOffset };
}

export function resolveProbe({ bits = 32, id = 0x12345678, pageBytes = 4096 } = {}) {
  if (bits === 16) id &= 65535;
  const f = fixture(`ORG 0
DI
LD SP,0xFFFE
call_site: CALL resolve${bits}
finished: HALT
ORG 0x100
INCLUDE "resolve.inc"
`, { pageBytes });
  const rootPage = 0x10, digits = bits / 8;
  for (let i = 0; i < 4; i++) f.memory.write(0xe020 + i, (id >>> (i * 8)) & 255);
  f.memory.write(0xe024, rootPage); f.memory.write(0xe025, 0);
  f.memory.write(0xe026, 0); f.memory.write(0xe027, 0);
  // Packed blocks, not a whole physical page per directory.
  for (let level = 0; level < digits; level++) {
    const digit = (id >>> ((digits - level - 1) * 8)) & 255;
    const page = level === digits - 1 ? 0x2a : rootPage;
    const offset = level === digits - 1 ? 0x321 : (level + 1) * 1024;
    f.memory.load(rootPage, level * 1024 + digit * 4, Uint8Array.of(page & 255, page >> 8, offset & 255, offset >> 8));
  }
  return f;
}

export function measured(f, endSymbol) {
  f.machine.run();
  const begin = f.machine.boundaries.find(b => b.pc === f.symbols.CALL_SITE);
  const end = f.machine.boundaries.find(b => b.pc === f.symbols.FINISHED);
  if (!begin || !end) throw Error('Probe did not return');
  return { tstates: end.tstates - begin.tstates, ioWrites: f.machine.io.length,
    stackBytes: 0xfffe - f.machine.minSp, codeBytes: f.symbols[endSymbol] - 0x100 };
}
